// Windows layer: window, input, sound output, save files.
#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include <windowsx.h>
#include <mmsystem.h>
#include <shlobj.h>
#include <dwmapi.h>
#undef RGB
#undef near
#undef far
#include "render.c"
#include "phys.c"
#include "track.c"
#include "mesh.c"
#include "sim.c"
#include "audio.c"
#include "game.c"
static HWND wnd;static bool running=true;static LARGE_INTEGER qf;static WINDOWPLACEMENT wp={.length=sizeof wp};static char sdir[MAX_PATH*3];
double plat_time(void){LARGE_INTEGER q;QueryPerformanceCounter(&q);return (double)q.QuadPart/qf.QuadPart;}
const char*plat_save_dir(void){return sdir;}
void plat_quit(void){running=false;}
// Write beside the real file, flush, then swap, so a crash never leaves half a save.
bool plat_atomic_write(const char*p,const void*d,size_t n){
  char t[MAX_PATH*3+8],b[MAX_PATH*3+8];snprintf(t,sizeof t,"%s.tmp",p);snprintf(b,sizeof b,"%s.bak",p);
  HANDLE f=CreateFileA(t,GENERIC_WRITE,0,0,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,0);if(f==INVALID_HANDLE_VALUE)return false;DWORD w=0;
  bool ok=WriteFile(f,d,(DWORD)n,&w,0)&&w==n&&FlushFileBuffers(f);CloseHandle(f);if(!ok)return false;
  if(GetFileAttributesA(p)!=INVALID_FILE_ATTRIBUTES&&ReplaceFileA(p,t,b,0,0,0))return true;
  return MoveFileExA(t,p,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=0;
}
void plat_toggle_fullscreen(void){
  DWORD s=GetWindowLongA(wnd,GWL_STYLE);
  if(s&WS_OVERLAPPEDWINDOW){MONITORINFO m={.cbSize=sizeof m};if(GetWindowPlacement(wnd,&wp)&&GetMonitorInfoA(MonitorFromWindow(wnd,MONITOR_DEFAULTTOPRIMARY),&m)){SetWindowLongA(wnd,GWL_STYLE,s&~WS_OVERLAPPEDWINDOW);SetWindowPos(wnd,HWND_TOP,m.rcMonitor.left,m.rcMonitor.top,m.rcMonitor.right-m.rcMonitor.left,m.rcMonitor.bottom-m.rcMonitor.top,SWP_NOOWNERZORDER|SWP_FRAMECHANGED);}}
  else{SetWindowLongA(wnd,GWL_STYLE,s|WS_OVERLAPPEDWINDOW);SetWindowPlacement(wnd,&wp);SetWindowPos(wnd,0,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOZORDER|SWP_NOOWNERZORDER|SWP_FRAMECHANGED);}
}
static int mapkey(WPARAM k){switch(k){case VK_ESCAPE:return KEY_ESC;case VK_LEFT:return KEY_LEFT;case VK_RIGHT:return KEY_RIGHT;case VK_UP:return KEY_UP;case VK_DOWN:return KEY_DOWN;case VK_F3:return KEY_F3;case VK_F5:return KEY_F5;case VK_F9:return KEY_F9;case VK_DELETE:return KEY_DEL;case VK_SHIFT:return KEY_SHIFT;case VK_CONTROL:return KEY_CTRL;case VK_BACK:return KEY_BACK;case VK_RETURN:return KEY_ENTER;case VK_NUMPAD1:case VK_NUMPAD2:case VK_NUMPAD3:case VK_NUMPAD4:return '1'+(int)(k-VK_NUMPAD1);}return k<256?(int)k:-1;}
static void step(void);
static LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){
  switch(m){
  case WM_CLOSE:case WM_DESTROY:running=false;return 0;
  case WM_ENDSESSION:if(w)autosave();return 0;
  case WM_ENTERSIZEMOVE:SetTimer(h,1,15,0);return 0;case WM_EXITSIZEMOVE:KillTimer(h,1);return 0;   // keep playing while the window is dragged
  case WM_TIMER:step();return 0;
  case WM_SYSCHAR:if(w==VK_RETURN)return 0;break;
  case WM_ERASEBKGND:return 1;
  case WM_GETMINMAXINFO:{RECT r={0,0,1040,680};UINT dpi=GetDpiForWindow(h);AdjustWindowRectExForDpi(&r,WS_OVERLAPPEDWINDOW,FALSE,0,dpi?dpi:96);((MINMAXINFO*)l)->ptMinTrackSize.x=r.right-r.left;((MINMAXINFO*)l)->ptMinTrackSize.y=r.bottom-r.top;return 0;}
  case WM_MOUSEMOVE:in_mouse((float)GET_X_LPARAM(l),(float)GET_Y_LPARAM(l));return 0;
  case WM_LBUTTONDOWN:SetCapture(h);in_button(0,true);return 0;case WM_LBUTTONUP:in_button(0,false);if(!In.down[1]&&!In.down[2])ReleaseCapture();return 0;
  case WM_RBUTTONDOWN:SetCapture(h);in_button(1,true);return 0;case WM_RBUTTONUP:in_button(1,false);if(!In.down[0]&&!In.down[2])ReleaseCapture();return 0;
  case WM_MBUTTONDOWN:SetCapture(h);in_button(2,true);return 0;case WM_MBUTTONUP:in_button(2,false);if(!In.down[0]&&!In.down[1])ReleaseCapture();return 0;
  case WM_MOUSEWHEEL:in_wheel(GET_WHEEL_DELTA_WPARAM(w)/120.0f);return 0;
  case WM_KEYDOWN:case WM_SYSKEYDOWN:if(w==VK_F11||(w==VK_RETURN&&(l&(1<<29)))){if(!(l&(1<<30)))plat_toggle_fullscreen();return 0;}if(w==VK_F4&&(l&(1<<29))){running=false;return 0;}in_key(mapkey(w),true);return 0;
  case WM_KEYUP:case WM_SYSKEYUP:in_key(mapkey(w),false);return 0;
  case WM_KILLFOCUS:in_release();return 0;
  }
  return DefWindowProcA(h,m,w,l);
}
#define ABUF 4
#define ALEN 1024
static DWORD WINAPI audio_thread(LPVOID a){
  (void)a;WAVEFORMATEX f={WAVE_FORMAT_PCM,2,RATE,RATE*4,4,16,0};HANDLE ev=CreateEventA(0,0,0,0);static s16 b[ABUF][ALEN*2];static WAVEHDR h[ABUF];
  while(running){ // if there is no sound device, or it is unplugged, try again every second
    HWAVEOUT o;if(waveOutOpen(&o,WAVE_MAPPER,&f,(DWORD_PTR)ev,0,CALLBACK_EVENT)!=MMSYSERR_NOERROR){Sleep(1000);continue;}
    bool ok=true;for(int i=0;i<ABUF;i++){memset(&h[i],0,sizeof h[i]);h[i].lpData=(char*)b[i];h[i].dwBufferLength=sizeof b[i];if(waveOutPrepareHeader(o,&h[i],sizeof h[i])!=MMSYSERR_NOERROR)ok=false;h[i].dwFlags|=WHDR_DONE;}
    double heard=plat_time();
    while(running&&ok){for(int i=0;i<ABUF;i++)if(h[i].dwFlags&WHDR_DONE){audio_mix(b[i],ALEN);h[i].dwFlags&=~WHDR_DONE;if(waveOutWrite(o,&h[i],sizeof h[i])!=MMSYSERR_NOERROR){ok=false;break;}heard=plat_time();}
      WaitForSingleObject(ev,50);if(plat_time()-heard>2)ok=false;}
    waveOutReset(o);for(int i=0;i<ABUF;i++)waveOutUnprepareHeader(o,&h[i],sizeof h[i]);waveOutClose(o);if(running)Sleep(500);
  }
  return 0;
}
static HDC dc;static double last_t;
static void step(void){ // one frame
  RECT r;GetClientRect(wnd,&r);int w=r.right,h=r.bottom;if(w<64||h<64||IsIconic(wnd)){aud_crowd=aud_ride=aud_rain=0;Sleep(30);last_t=plat_time();return;}
  double now=plat_time();float dt=(float)(now-last_t);last_t=now;u32*px=game_frame(w,h,dt);
  int vis=0;for(int i=0;i<W->ng;i++)vis+=W->g[i].used;aud_crowd=clampf(vis/400.f,0,1)*(G.menu?.2f:1);float rv=0;for(int i=0;i<MAXCOAST;i++)if(W->co[i].used&&W->co[i].ok)for(int t=0;t<W->co[i].trains;t++)rv=MAXI(rv,W->co[i].tr[t].v/8);aud_ride=G.speed&&!G.menu?clampf(rv,0,1)*.7f:0;aud_rain=W->weather==2?W->wet:0;
  BITMAPINFO bi={0};bi.bmiHeader.biSize=sizeof bi.bmiHeader;bi.bmiHeader.biWidth=w;bi.bmiHeader.biHeight=-h;bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;
  SetDIBitsToDevice(dc,0,0,w,h,0,0,0,h,px,&bi,DIB_RGB_COLORS);GdiFlush();
  if(FAILED(DwmFlush())){double left=1/60.0-(plat_time()-now);if(left>.001)Sleep((DWORD)(left*1000));return;}
  // Normally that waits for the screen. If several frames in a row took under half a refresh it does not, so wait here instead.
  static int quick;static double per=1/60.0;static int ask;if(ask++%600==0){DWM_TIMING_INFO ti={.cbSize=sizeof ti};if(SUCCEEDED(DwmGetCompositionTimingInfo(0,&ti))&&ti.qpcRefreshPeriod>0)per=clampf((float)((double)ti.qpcRefreshPeriod/qf.QuadPart),1/500.f,1/24.f);}
  double took=plat_time()-now;if(took<per*.5)quick++;else quick=0;
  if(quick>5&&per-took>.001)Sleep((DWORD)((per-took)*1000));
}
// If the game ever crashes, leave a note of where next to the saves.
static LONG WINAPI crashed(EXCEPTION_POINTERS*e){
  char p[MAX_PATH*3+16];snprintf(p,sizeof p,"%scrash.txt",sdir);FILE*f=fopen(p,"w");
  if(f){fprintf(f,"Loop & Ledger 0.1.0 stopped: code %08lx at LoopAndLedger.exe+0x%llx\ntick %d, day %d, tool %d, %dx%d\n",e->ExceptionRecord->ExceptionCode,(unsigned long long)((char*)e->ExceptionRecord->ExceptionAddress-(char*)GetModuleHandleA(0)),W?W->tick:-1,W?W->day:-1,G.tool,V.w,V.h);fclose(f);}
  MessageBoxA(0,"The game hit an error and has to close. Your last autosave is safe.\nDetails are in crash.txt, beside your saves.","Loop & Ledger",MB_ICONERROR);return EXCEPTION_EXECUTE_HANDLER;
}
static __attribute__((noinline)) int game_main(HINSTANCE hi,LPSTR cmd){
  QueryPerformanceFrequency(&qf);SetUnhandledExceptionFilter(crashed);
  SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
  char base[MAX_PATH]="";if(SHGetFolderPathA(0,CSIDL_LOCAL_APPDATA,0,0,base)==S_OK)snprintf(sdir,sizeof sdir,"%s\\LoopAndLedger\\",base);else snprintf(sdir,sizeof sdir,".\\");CreateDirectoryA(sdir,0);
  SYSTEM_INFO si;GetSystemInfo(&si);int th=(int)si.dwNumberOfProcessors;th=th>=12?8:th>2?th-1:th;const char*ta=strstr(cmd,"-threads ");if(ta)th=atoi(ta+9);jobs_init(th);
  WNDCLASSA wc={0};wc.style=CS_OWNDC;wc.lpfnWndProc=proc;wc.hInstance=hi;wc.lpszClassName="LoopAndLedger";wc.hCursor=LoadCursorA(0,IDC_ARROW);wc.hIcon=LoadIconA(hi,"APPICON");RegisterClassA(&wc);
  int sw=GetSystemMetrics(SM_CXSCREEN),sh=GetSystemMetrics(SM_CYSCREEN),ww=MINI(sw*85/100,2560),wh=MINI(sh*85/100,1440);bool win=strstr(cmd,"-window")!=0;
  wnd=CreateWindowA("LoopAndLedger","Loop & Ledger",WS_OVERLAPPEDWINDOW|WS_VISIBLE,(sw-ww)/2,(sh-wh)/2,ww,wh,0,0,hi,0);if(!wnd){MessageBoxA(0,"Could not open a window.","Loop & Ledger",MB_ICONERROR);return 1;}
  if(!win)plat_toggle_fullscreen();
  dc=GetDC(wnd);timeBeginPeriod(1);game_init();HANDLE at=CreateThread(0,0,audio_thread,0,0,0);last_t=plat_time();
  bool smoke=strstr(cmd,"-smoke")!=0;int frames=0;
  while(running){
    MSG m;while(PeekMessageA(&m,0,0,0,PM_REMOVE)){if(m.message==WM_QUIT)running=false;TranslateMessage(&m);DispatchMessageA(&m);}
    if(running)step();
    if(smoke&&++frames==60){bool ok=world_save("smoketest");return ok?0:2;}
  }
  // closing the window never costs progress
  while(!autosave()&&MessageBoxA(wnd,"The park could not be saved. The disk may be full.\nTry again, or cancel to close without saving.","Loop & Ledger",MB_RETRYCANCEL|MB_ICONWARNING)==IDRETRY);
  if(at)WaitForSingleObject(at,1500);
  timeEndPeriod(1);return 0;
}
// Built without AVX, so that an old processor gets a message instead of a crash.
__attribute__((target("no-avx"))) int WINAPI WinMain(HINSTANCE hi,HINSTANCE p,LPSTR cmd,int show){
  (void)p;(void)show;__builtin_cpu_init();if(!__builtin_cpu_supports("avx2")||!__builtin_cpu_supports("fma")){MessageBoxA(0,"This game needs a processor with AVX2 (most made since 2013).","Loop & Ledger",MB_ICONERROR);return 1;}
  return game_main(hi,cmd);
}
