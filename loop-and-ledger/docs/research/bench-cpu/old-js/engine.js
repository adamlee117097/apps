// Original procedurally generated isometric scene; no third-party art. Works in Node and browser (globalThis.Engine).
(function(G){
const PAD=80;
function rng(s){return()=>{s|=0;s=s+0x6D2B79F5|0;let t=Math.imul(s^s>>>15,1|s);t=t+Math.imul(t^t>>>7,61|t)^t;return((t^t>>>14)>>>0)/4294967296}}
function art(){ // 8-bit indexed sprites, index 0 = transparent
  const r=rng(7), pal=new Uint32Array(256);
  for(let i=1;i<256;i++){const h=i>>4,l=(i&15)/15; const c=[[90,160,60],[120,180,80],[150,110,70],[200,60,60],[60,90,200],[220,190,60],[160,80,180],[240,200,170],[70,70,80],[60,120,40],[40,100,50],[180,180,190],[240,130,50],[60,180,180],[230,230,230],[110,80,50]][h];
    pal[i]=(255<<24)|((c[2]*(.35+.65*l)|0)<<16)|((c[1]*(.35+.65*l)|0)<<8)|(c[0]*(.35+.65*l)|0);}
  const S=[];
  const add=(w,h,f)=>{const p=new Uint8Array(w*h);for(let y=0;y<h;y++)for(let x=0;x<w;x++)p[y*w+x]=f(x,y);S.push({w,h,p});return S.length-1};
  const tiles=[];for(let k=0;k<8;k++)tiles.push(add(64,32,(x,y)=>{const m=y<16?y:31-y;const half=2*(m+1);return x>=32-half&&x<32+half?(k&1?16:0)+6+((r()*5)|0):0}));
  const scen=[];for(let k=0;k<8;k++)scen.push(add(48,64,(x,y)=>{ if(y>50)return Math.abs(x-24)<4?0xF0+5+((r()*6)|0):0; const dx=(x-24)/22,dy=(y-27)/26,d=dx*dx+dy*dy; return d<.75+.25*r()?0x90+(k&1?16:0)+4+((r()*9)|0):0}));
  const guests=[];for(let k=0;k<64;k++){const c=[0x30,0x40,0x50,0x60,0xC0,0xD0,0xE0,0xB0][k>>3];const ph=k&7;
    guests.push(add(12,20,(x,y)=>{const dx=x-5.5; if(y<6)return dx*dx+(y-3)*(y-3)<9?0x70+8+(x&3):0; if(y<13)return Math.abs(dx)<(y==6?3:4.6)?c+6+((x+y)&7):0;
      const o=Math.sin(ph/8*6.283)*2.5*(y-12)/7; return Math.abs(dx-2+o)<1.6||Math.abs(dx+2-o)<1.6?0x40+3+(x&3):0}))}
  return{pal,S,tiles,scen,guests};
}
function pack(A,mem){ // lay all sprites in one buffer: raw8, raw32, rle (row: n,(skip,len)*) as Uint16 + packed pixels 8/32
  let raw=0,pk=0,rl=0;const info=[];
  for(const s of A.S){const st=(s.w+15)&~15;info.push({w:s.w,h:s.h,st,raw,pk,rl});raw+=st*s.h+16;
    for(let y=0;y<s.h;y++){let x=0,n=0;while(x<s.w){while(x<s.w&&!s.p[y*s.w+x])x++;if(x>=s.w)break;while(x<s.w&&s.p[y*s.w+x]){x++;pk++}n++}rl+=1+2*n}}
  return{raw,pk,rl,info};
}
function create(W,H,nG,mem){ // mem: optional WebAssembly.Memory
  const A=art(),P=pack(A),SW=W+2*PAD,SH=H+2*PAD,N=SW*SH;
  let off=65536;const al=n=>{const o=off;off=(off+n+63)&~63;return o};
  const o={fb32:al(N*4),bg32:al(N*4),fb8:al(N),bg8:al(N),out:al(W*H*4),raw8:al(P.raw),raw32:al(P.raw*4),pk8:al(P.pk),pk32:al(P.pk*4),rl:al(P.rl*2),pal:al(1024),list:al(16*40000)};
  let buf; if(mem){const need=(off>>16)+1-(mem.buffer.byteLength>>16);if(need>0)mem.grow(need);buf=mem.buffer}else buf=new ArrayBuffer(off);
  const v={fb32:new Uint32Array(buf,o.fb32,N),bg32:new Uint32Array(buf,o.bg32,N),fb8:new Uint8Array(buf,o.fb8,N),bg8:new Uint8Array(buf,o.bg8,N),out:new Uint32Array(buf,o.out,W*H),raw8:new Uint8Array(buf,o.raw8,P.raw),raw32:new Uint32Array(buf,o.raw32,P.raw),pk8:new Uint8Array(buf,o.pk8,P.pk),pk32:new Uint32Array(buf,o.pk32,P.pk),rl:new Uint16Array(buf,o.rl,P.rl),pal:new Uint32Array(buf,o.pal,256)};
  v.pal.set(A.pal);
  {let pk=0,rl=0;A.S.forEach((s,i)=>{const I=P.info[i];for(let y=0;y<s.h;y++){for(let x=0;x<s.w;x++){const c=s.p[y*s.w+x];v.raw8[I.raw+y*I.st+x]=c;v.raw32[I.raw+y*I.st+x]=c?A.pal[c]:0}
    const nI=rl++;let n=0,x=0,last=0;while(x<s.w){while(x<s.w&&!s.p[y*s.w+x])x++;if(x>=s.w)break;const b=x;while(x<s.w&&s.p[y*s.w+x]){const c=s.p[y*s.w+x];v.pk8[pk]=c;v.pk32[pk]=A.pal[c];pk++;x++}v.rl[rl++]=b-last;v.rl[rl++]=x-b;last=x;n++}v.rl[nI]=n}})}
  const n=P.info.length,iw=new Int32Array(n),ih=new Int32Array(n),ist=new Int32Array(n),iraw=new Int32Array(n),ipk=new Int32Array(n),irl=new Int32Array(n);
  P.info.forEach((I,i)=>{iw[i]=I.w;ih[i]=I.h;ist[i]=I.st;iraw[i]=I.raw;ipk[i]=I.pk;irl[i]=I.rl});
  // ---- draw list: ground, then scenery + guests sorted by foot row (counting sort each frame)
  const r=rng(42);const gL=[];for(let row=-1;row*16<H+16;row++)for(let c=-1;c*64<W+64;c++)gL.push(A.tiles[(r()*8)|0],PAD+c*64+(row&1?32:0),PAD+row*16-16);
  const ground=new Int32Array(gL.filter((_,i)=>1)),nGround=ground.length/3;
  const sc=[];for(let row=0;row*16<H;row++)for(let c=0;c*64<W;c++)if(r()<.2)sc.push([A.scen[(r()*8)|0],PAD+c*64+(row&1?32:0)-24+8,PAD+row*16-64+8,row*16+8]);
  const nS=sc.length,tot=nS+nG;
  const gx=new Float64Array(nG),gy=new Float64Array(nG),vx=new Float64Array(nG),vy=new Float64Array(nG),gk=new Uint8Array(nG);
  for(let i=0;i<nG;i++){gx[i]=r()*(W-1);gy[i]=r()*(H-1);const a=r()*4|0;vx[i]=(a&1?1:-1)*.8;vy[i]=(a&2?1:-1)*.4;gk[i]=(r()*8|0)*8}
  const spr=new Int32Array(tot),X=new Int32Array(tot),Y=new Int32Array(tot),foot=new Int32Array(tot),ord=new Int32Array(tot),cnt=new Int32Array(H+2);
  const pX=new Int32Array(tot),pY=new Int32Array(tot);
  sc.forEach((s,i)=>{spr[i]=s[0];X[i]=pX[i]=s[1];Y[i]=pY[i]=s[2];foot[i]=Math.min(H-1,s[3])});
  let fr=0;
  function step(){fr++;pX.set(X);pY.set(Y);for(let i=0;i<nG;i++){let x=gx[i]+vx[i],y=gy[i]+vy[i];if(x<0||x>=W){vx[i]=-vx[i];x=gx[i]}if(y<0||y>=H){vy[i]=-vy[i];y=gy[i]}gx[i]=x;gy[i]=y;const j=nS+i;spr[j]=A.guests[gk[i]+((fr>>2)+i&7)];X[j]=PAD+(x|0)-6;Y[j]=PAD+(y|0)-19;foot[j]=y|0}
    cnt.fill(0);for(let i=0;i<tot;i++)cnt[foot[i]+1]++;for(let y=1;y<=H;y++)cnt[y]+=cnt[y-1];for(let i=0;i<tot;i++)ord[cnt[foot[i]]++]=i;}
  // ---- blitters. d = framebuffer view
  const {raw8,raw32,pk8,pk32,rl,pal}=v;
  function rect32(d,s,x,y){const w=iw[s],h=ih[s],st=ist[s]-w;let p=iraw[s],q=y*SW+x;const ds=SW-w;for(let j=0;j<h;j++){for(let i=0;i<w;i++)d[q++]=raw32[p++];p+=st;q+=ds}}
  function rect8(d,s,x,y){const w=iw[s],h=ih[s],st=ist[s]-w;let p=iraw[s],q=y*SW+x;const ds=SW-w;for(let j=0;j<h;j++){for(let i=0;i<w;i++)d[q++]=raw8[p++];p+=st;q+=ds}}
  function key32(d,s,x,y){const w=iw[s],h=ih[s],st=ist[s]-w;let p=iraw[s],q=y*SW+x;const ds=SW-w;for(let j=0;j<h;j++){for(let i=0;i<w;i++){const c=raw32[p++];if(c!==0)d[q]=c;q++}p+=st;q+=ds}}
  function key8(d,s,x,y){const w=iw[s],h=ih[s],st=ist[s]-w;let p=iraw[s],q=y*SW+x;const ds=SW-w;for(let j=0;j<h;j++){for(let i=0;i<w;i++){const c=raw8[p++];if(c!==0)d[q]=c;q++}p+=st;q+=ds}}
  function rle32(d,s,x,y){const h=ih[s];let p=ipk[s],t=irl[s],row=y*SW+x;for(let j=0;j<h;j++,row+=SW){let q=row;for(let n=rl[t++];n>0;n--){q+=rl[t++];const e=q+rl[t++];while(q<e)d[q++]=pk32[p++]}}}
  function rle8(d,s,x,y){const h=ih[s];let p=ipk[s],t=irl[s],row=y*SW+x;for(let j=0;j<h;j++,row+=SW){let q=row;for(let n=rl[t++];n>0;n--){q+=rl[t++];const e=q+rl[t++];while(q<e)d[q++]=pk8[p++]}}}
  function key32clip(d,s,x,y,x0,y0,x1,y1){let a=x<x0?x0-x:0,b=y<y0?y0-y:0;const w=Math.min(iw[s],x1-x),h=Math.min(ih[s],y1-y);if(a>=w||b>=h)return;for(let j=b;j<h;j++){let p=iraw[s]+j*ist[s]+a,q=(y+j)*SW+x+a;for(let i=a;i<w;i++){const c=raw32[p++];if(c!==0)d[q]=c;q++}}}
  function groundWith(f,d){for(let i=0,k=0;i<nGround;i++,k+=3)f(d,ground[k],ground[k+1],ground[k+2])}
  function objsWith(f,d){for(let i=0;i<tot;i++){const j=ord[i];f(d,spr[j],X[j],Y[j])}}
  // separate copies per blitter keep call sites monomorphic
  const mk=(f)=>({g:new Function('f','ground','n','d','for(let i=0,k=0;i<n;i++,k+=3)f(d,ground[k],ground[k+1],ground[k+2])').bind(null,f,ground,nGround),
                  o:new Function('f','ord','spr','X','Y','n','d','for(let i=0;i<n;i++){const j=ord[i];f(d,spr[j],X[j],Y[j])}').bind(null,f,ord,spr,X,Y,tot)});
  const R={rect32:mk(rect32),rect8:mk(rect8),key32:mk(key32),key8:mk(key8),rle32:mk(rle32),rle8:mk(rle8)};
  function expand(){const s=v.fb8,d=v.out;let q=0;for(let y=0;y<H;y++){let p=(y+PAD)*SW+PAD;for(let x=0;x<W;x++)d[q++]=pal[s[p++]]}}
  function crop(){const s=v.fb32,d=v.out;for(let y=0;y<H;y++){const p=(y+PAD)*SW+PAD;d.set(s.subarray(p,p+W),y*W)}}
  R.rle32.g(v.bg32);R.rle8.g(v.bg8);
  // dirty cells, 32px
  const CW=Math.ceil(W/32),CH=Math.ceil(H/32),cell=new Uint8Array(CW*CH);let rects=[];
  function mark(x,y,w,h){x-=PAD;y-=PAD;const a=Math.max(0,x>>5),b=Math.min(CW-1,(x+w-1)>>5),c=Math.max(0,y>>5),e=Math.min(CH-1,(y+h-1)>>5);for(let j=c;j<=e;j++)for(let i=a;i<=b;i++)cell[j*CW+i]=1}
  function dirty(){cell.fill(0);for(let i=nS;i<tot;i++){mark(pX[i],pY[i],12,20);mark(X[i],Y[i],12,20)}
    rects=[];let nc=0;for(let j=0;j<CH;j++)for(let i=0;i<CW;i++)if(cell[j*CW+i]){const b=i;while(i<CW&&cell[j*CW+i]){i++;nc++}rects.push(b*32,j*32,Math.min(W,i*32),Math.min(H,j*32+32))}
    const d=v.fb32,b=v.bg32;
    for(let k=0;k<rects.length;k+=4){const x0=rects[k]+PAD,y0=rects[k+1]+PAD,x1=rects[k+2]+PAD,y1=rects[k+3]+PAD;
      for(let y=y0;y<y1;y++){const p=y*SW;d.set(b.subarray(p+x0,p+x1),p+x0)}
      // objects whose foot could reach this band: foot in [top, bottom+64)
      const f0=Math.max(0,rects[k+1]-1),f1=Math.min(H,rects[k+3]+64);
      for(let i=f0?cnt[f0-1]:0,e=cnt[f1-1];i<e;i++){const j=ord[i],s=spr[j];if(X[j]<x1&&X[j]+iw[s]>x0&&Y[j]<y1&&Y[j]+ih[s]>y0)key32clip(d,s,X[j],Y[j],x0,y0,x1,y1)}}
    return nc/(CW*CH)}
  const modes={
    'opaque rect 32 (upper bound, wrong image)':()=>{R.rect32.g(v.fb32);R.rect32.o(v.fb32)},
    'key-test 32':()=>{R.key32.g(v.fb32);R.key32.o(v.fb32)},
    'RLE 32':()=>{R.rle32.g(v.fb32);R.rle32.o(v.fb32)},
    'key-test 8+pal':()=>{R.key8.g(v.fb8);R.key8.o(v.fb8);expand()},
    'RLE 8+pal':()=>{R.rle8.g(v.fb8);R.rle8.o(v.fb8);expand()},
    'cached ground + RLE 32':()=>{v.fb32.set(v.bg32);R.rle32.o(v.fb32)},
    'cached ground + RLE 8+pal':()=>{v.fb8.set(v.bg8);R.rle8.o(v.fb8);expand()},
    'dirty cells 32':()=>{dirty()},
  };
  const hash=(a,pad)=>{let h=0;for(let y=0;y<H;y++)for(let x=0;x<W;x++)h=Math.imul(h^a[pad?(y+PAD)*SW+PAD+x:y*W+x],16777619)+x|0;return h>>>0};
  return{W,H,SW,SH,PAD,N,v,o,A,P,buf,step,modes,R,expand,crop,hash,dirty,rects:()=>rects,nGround,nS,tot,ground,ord,spr,X,Y,iw,ih,ist,iraw,ipk,irl,CW,CH};
}
G.Engine={create,PAD};
})(globalThis);
