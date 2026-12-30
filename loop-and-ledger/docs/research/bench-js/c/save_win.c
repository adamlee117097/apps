#include <windows.h>
#include <stdio.h>
#include <stdint.h>
typedef struct{char magic[4];uint32_t version,size,crc;}Hdr;
/* 0 = ok. Writes path.tmp in the same folder, flushes it, then swaps it in, keeping path.bak. */
int save_atomic(const wchar_t*path,const Hdr*h,const void*buf){wchar_t t[MAX_PATH],b[MAX_PATH];if(wcslen(path)+5>MAX_PATH)return 1;swprintf(t,MAX_PATH,L"%ls.tmp",path);swprintf(b,MAX_PATH,L"%ls.bak",path);
 HANDLE f=CreateFileW(t,GENERIC_WRITE,0,0,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,0);if(f==INVALID_HANDLE_VALUE)return 2;DWORD w;
 BOOL ok=WriteFile(f,h,sizeof*h,&w,0)&&w==sizeof*h&&WriteFile(f,buf,h->size,&w,0)&&w==h->size&&FlushFileBuffers(f);ok=CloseHandle(f)&&ok;if(!ok){DeleteFileW(t);return 3;}
 if(GetFileAttributesW(path)==INVALID_FILE_ATTRIBUTES)return MoveFileExW(t,path,MOVEFILE_WRITE_THROUGH)?0:4;
 return ReplaceFileW(path,t,b,0,0,0)?0:5;}
int main(void){Hdr h={{'P','A','R','K'},1,4,0};return save_atomic(L"x.sav",&h,"data");}
