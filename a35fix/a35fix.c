// a35fix: a small DLL that FirefallClient.exe loads in place of xinput1_3.dll (it forwards to xinput1_4.dll). No game file is changed.
// 1) Mouse ("souris"): the game recenters the cursor every frame (SetCursorPos). Under Wine on macOS each recentering drops the pending mouse moves,
//    so the camera turns in steps. Here the recentering becomes virtual while the real cursor stays away from the edges: no move is lost.
//    A35_SOURIS=0 in the environment turns this part off.
// 2) Probe ("sonde", only with A35_SONDE=1): time of every frame, draws per frame, rate of a few calls, occlusion queries (issued, zero results),
//    x87 control word of the render thread. Output: C:\a35test\sonde-<pid>.log and images-<pid>.bin (four 16-bit values per frame: time in 10 µs, draws, queries issued, zero results). The log text is in French.
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
static unsigned long long tsc(void){ unsigned lo,hi; __asm__ volatile("rdtsc":"=a"(lo),"=d"(hi)); return ((unsigned long long)hi<<32)|lo; }
/* ---- xinput forwarding ---- */
static HMODULE xi; static FARPROC xf[4];
static void xload(void){ if(xi) return; HMODULE m=LoadLibraryA("xinput1_4.dll"); xf[0]=GetProcAddress(m,"XInputGetState"); xf[1]=GetProcAddress(m,"XInputSetState"); xf[2]=GetProcAddress(m,"XInputGetCapabilities"); xf[3]=GetProcAddress(m,"XInputEnable"); xi=m; }
DWORD WINAPI XInputGetState(DWORD i,void*s){ xload(); return xf[0]?((DWORD(WINAPI*)(DWORD,void*))xf[0])(i,s):1167; }
DWORD WINAPI XInputSetState(DWORD i,void*s){ xload(); return xf[1]?((DWORD(WINAPI*)(DWORD,void*))xf[1])(i,s):1167; }
DWORD WINAPI XInputGetCapabilities(DWORD i,DWORD f,void*c){ xload(); return xf[2]?((DWORD(WINAPI*)(DWORD,DWORD,void*))xf[2])(i,f,c):1167; }
void  WINAPI XInputEnable(BOOL e){ xload(); if(xf[3]) ((void(WINAPI*)(BOOL))xf[3])(e); }
/* ---- counters ---- */
static volatile LONG c_tgt,c_qpc,c_tick,c_sleep,c_wait,c_set,c_pulse,c_yield,c_draw,c_frames; static unsigned long long w_main,s_main; static DWORD main_tid;
static HANDLE flog,fbin; static unsigned short fbuf[512]; static int fn; static unsigned long long last,sec0,ftmax,ftsum; static LONG l_tgt,l_qpc,l_tick,l_sleep,l_wait,l_set,l_pulse,l_yield,l_draw,l_frames; static int over33,over50,over100; static long dsum;
static DWORD (WINAPI *o_tgt)(void); static BOOL (WINAPI *o_qpc)(LARGE_INTEGER*); static DWORD (WINAPI *o_tick)(void); static void (WINAPI *o_sleep)(DWORD);
static DWORD (WINAPI *o_wait)(HANDLE,DWORD); static BOOL (WINAPI *o_set)(HANDLE); static BOOL (WINAPI *o_pulse)(HANDLE); static BOOL (WINAPI *o_yield)(void);
static DWORD WINAPI h_tgt(void){ c_tgt++; return o_tgt(); }
static BOOL WINAPI h_qpc(LARGE_INTEGER*p){ c_qpc++; return o_qpc(p); }
static DWORD WINAPI h_tick(void){ c_tick++; return o_tick(); }
static void WINAPI h_sleep(DWORD ms){ c_sleep++; if(GetCurrentThreadId()==main_tid){ unsigned long long t=tsc(); o_sleep(ms); s_main+=tsc()-t; } else o_sleep(ms); }
static DWORD WINAPI h_wait(HANDLE h,DWORD ms){ c_wait++; if(GetCurrentThreadId()==main_tid){ unsigned long long t=tsc(); DWORD r=o_wait(h,ms); w_main+=tsc()-t; return r; } return o_wait(h,ms); }
static BOOL WINAPI h_set(HANDLE h){ c_set++; return o_set(h); }
static BOOL WINAPI h_pulse(HANDLE h){ c_pulse++; return o_pulse(h); }
static BOOL WINAPI h_yield(void){ c_yield++; return o_yield(); }
static volatile LONG c_scp,c_gcp,c_clip,c_raw,c_rawabs; static LONG l_scp,l_gcp,l_clip,l_raw,l_rawabs; static long rdx,rdy,radx,rady; static int clip_on;
static BOOL (WINAPI *o_scp)(int,int); static BOOL (WINAPI *o_gcp)(POINT*); static BOOL (WINAPI *o_clip)(const RECT*); static UINT (WINAPI *o_raw)(HRAWINPUT,UINT,void*,UINT*,UINT);
static int souris=1; static POINT off; static RECT clipr; static volatile LONG c_virt,c_reel; static LONG l_virt,l_reel;
static BOOL WINAPI h_scp(int x,int y){ c_scp++;
  if(souris&&clip_on){ POINT r; if(o_gcp(&r)){ LONG mx=(clipr.right-clipr.left)/4, my=(clipr.bottom-clipr.top)/4;
      if(r.x>=clipr.left+mx&&r.x<clipr.right-mx&&r.y>=clipr.top+my&&r.y<clipr.bottom-my){ off.x=r.x-x; off.y=r.y-y; c_virt++; return TRUE; } } }   /* virtual recentering */
  off.x=off.y=0; c_reel++; return o_scp(x,y); }
static BOOL WINAPI h_gcp(POINT*p){ BOOL r=o_gcp(p); c_gcp++; if(r&&p){ p->x-=off.x; p->y-=off.y; } return r; }
static BOOL WINAPI h_clip(const RECT*r){ c_clip++; if(r&&r->right-r->left>200&&r->bottom-r->top>200){ clipr=*r; clip_on=1; } else { if(clip_on&&(off.x||off.y)){ POINT p; if(o_gcp(&p)) o_scp(p.x-off.x,p.y-off.y); }   /* mouse look ends: the cursor shows up where the game expects it */
    clip_on=0; off.x=off.y=0; } return o_clip(r); }
static UINT WINAPI h_raw(HRAWINPUT h,UINT cmd,void*d,UINT*sz,UINT hs){ UINT r=o_raw(h,cmd,d,sz,hs);
  if(cmd==RID_INPUT&&d&&r!=(UINT)-1){ RAWINPUT*ri=(RAWINPUT*)d; if(ri->header.dwType==RIM_TYPEMOUSE&&(ri->data.mouse.lLastX||ri->data.mouse.lLastY)){ c_raw++; if(ri->data.mouse.usFlags&MOUSE_MOVE_ABSOLUTE) c_rawabs++; rdx+=ri->data.mouse.lLastX; rdy+=ri->data.mouse.lLastY; radx+=labs(ri->data.mouse.lLastX); rady+=labs(ri->data.mouse.lLastY); } }
  return r; }
static volatile LONG q_cre,q_beg,q_ok0,q_ok1,q_wait; static LONG lq_beg,lq_ok0,lq_ok1,lq_wait,fq_beg,fq_ok0; static void *o_qissue,*o_qget,*o_crq;
static void put(const char*s){ DWORD w; if(flog!=INVALID_HANDLE_VALUE) WriteFile(flog,s,(DWORD)strlen(s),&w,0); }
/* ---- Direct3D 9: Present and draws ---- */
typedef HRESULT (WINAPI *present_t)(void*,const RECT*,const RECT*,HWND,const void*);
static present_t o_present; static void *o_dp,*o_dip,*o_dpup,*o_dipup;
static HRESULT WINAPI h_present(void*d,const RECT*a,const RECT*b,HWND w,const void*r){
  unsigned long long now=tsc(); main_tid=GetCurrentThreadId();
  if(last){ unsigned long long dt=now-last; unsigned v=(unsigned)(dt/10000); if(v>65535)v=65535; fbuf[fn++]=(unsigned short)v; fbuf[fn++]=(unsigned short)(c_draw-l_draw>65535?65535:c_draw-l_draw); { LONG b=q_beg-fq_beg,z=q_ok0-fq_ok0; fbuf[fn++]=(unsigned short)(b>65535?65535:b); fbuf[fn++]=(unsigned short)(z>65535?65535:z); fq_beg=q_beg; fq_ok0=q_ok0; } dsum+=c_draw-l_draw; l_draw=c_draw;
    ftsum+=dt; if(dt>ftmax)ftmax=dt; if(dt>33333333)over33++; if(dt>50000000)over50++; if(dt>100000000)over100++; c_frames++;
    if(fn>=512){ DWORD wr; if(fbin!=INVALID_HANDLE_VALUE) WriteFile(fbin,fbuf,sizeof fbuf,&wr,0); fn=0; }
    if(now-sec0>=1000000000ULL){ char s[400]; LONG f=c_frames-l_frames; double k=1e9/(double)(now-sec0);
      snprintf(s,sizeof s,"img %ld moy_ms %.1f max_ms %.1f >33ms %d >50ms %d >100ms %d dessins/img %ld | timeGetTime/s %.0f qpc/s %.0f tick/s %.0f sleep/s %.0f wait/s %.0f set/s %.0f pulse/s %.0f yield/s %.0f | fil principal: attente %.1f ms/s sommeil %.1f ms/s\r\n",
        f,f?ftsum/1e6/f:0,ftmax/1e6,over33,over50,over100,f?(long)dsum/f:0L,(c_tgt-l_tgt)*k,(c_qpc-l_qpc)*k,(c_tick-l_tick)*k,(c_sleep-l_sleep)*k,(c_wait-l_wait)*k,(c_set-l_set)*k,(c_pulse-l_pulse)*k,(c_yield-l_yield)*k,w_main/1e6,s_main/1e6);
      put(s); { unsigned short cw=0; unsigned mx=0; SYSTEMTIME st; __asm__ volatile("fnstcw %0":"=m"(cw)); __asm__ volatile("stmxcsr %0":"=m"(mx)); GetLocalTime(&st);
        snprintf(s,sizeof s,"   %02d:%02d:%02d image_n %ld | x87 cw=0x%04x (precision %s) mxcsr=0x%04x | occlusion: crees %ld, emis/img %.1f, resultats nuls/img %.1f, visibles/img %.1f, pas prets/img %.1f\r\n",st.wHour,st.wMinute,st.wSecond,(long)c_frames,cw,((cw>>8)&3)==0?"24 bits":((cw>>8)&3)==2?"53 bits":((cw>>8)&3)==3?"64 bits":"?",mx,(long)q_cre,f?(double)(q_beg-lq_beg)/f:0,f?(double)(q_ok0-lq_ok0)/f:0,f?(double)(q_ok1-lq_ok1)/f:0,f?(double)(q_wait-lq_wait)/f:0);
        put(s); lq_beg=q_beg; lq_ok0=q_ok0; lq_ok1=q_ok1; lq_wait=q_wait; }
      snprintf(s,sizeof s,"   souris: SetCursorPos/s %.0f (virtuels %ld, reels %ld) GetCursorPos/s %.0f ClipCursor/s %.0f (actif %d) | bruts/s %.0f dont absolus %.0f, somme dx %ld dy %ld, |dx| %ld |dy| %ld\r\n",(c_scp-l_scp)*k,(long)(c_virt-l_virt),(long)(c_reel-l_reel),(c_gcp-l_gcp)*k,(c_clip-l_clip)*k,clip_on,(c_raw-l_raw)*k,(c_rawabs-l_rawabs)*k,rdx,rdy,radx,rady);
      if((c_scp-l_scp)||(c_raw-l_raw)) put(s); l_scp=c_scp; l_virt=c_virt; l_reel=c_reel; l_gcp=c_gcp; l_clip=c_clip; l_raw=c_raw; l_rawabs=c_rawabs; rdx=rdy=radx=rady=0;
      l_frames=c_frames; l_tgt=c_tgt; l_qpc=c_qpc; l_tick=c_tick; l_sleep=c_sleep; l_wait=c_wait; l_set=c_set; l_pulse=c_pulse; l_yield=c_yield; w_main=s_main=0; ftsum=ftmax=0; dsum=0; over33=over50=over100=0; sec0=now; }
  } else sec0=now;
  last=now; return o_present(d,a,b,w,r); }
static HRESULT WINAPI h_dp(void*d,int t,UINT s,UINT n){ c_draw++; return ((HRESULT(WINAPI*)(void*,int,UINT,UINT))o_dp)(d,t,s,n); }
static HRESULT WINAPI h_dip(void*d,int t,INT b,UINT m,UINT nv,UINT si,UINT n){ c_draw++; return ((HRESULT(WINAPI*)(void*,int,INT,UINT,UINT,UINT,UINT))o_dip)(d,t,b,m,nv,si,n); }
static HRESULT WINAPI h_dpup(void*d,int t,UINT n,const void*v,UINT st){ c_draw++; return ((HRESULT(WINAPI*)(void*,int,UINT,const void*,UINT))o_dpup)(d,t,n,v,st); }
static HRESULT WINAPI h_dipup(void*d,int t,UINT mi,UINT nv,UINT n,const void*i,int f,const void*v,UINT st){ c_draw++; return ((HRESULT(WINAPI*)(void*,int,UINT,UINT,UINT,const void*,int,const void*,UINT))o_dipup)(d,t,mi,nv,n,i,f,v,st); }
static void vt(void**tab,int idx,void*h,void**old){ DWORD p; if(tab[idx]==h) return; if(VirtualProtect(&tab[idx],sizeof(void*),PAGE_EXECUTE_READWRITE,&p)){ if(old&&!*old)*old=tab[idx]; tab[idx]=h; VirtualProtect(&tab[idx],sizeof(void*),p,&p); } }
/* ---- occlusion queries (IDirect3DQuery9, type 9): issued, zero / non-zero results, not ready yet ---- */
static int qtype(void*q){ void**t=*(void***)q; return ((int(WINAPI*)(void*))t[4])(q); }
static HRESULT WINAPI h_qissue(void*q,DWORD fl){ if((fl&2)&&qtype(q)==9) q_beg++; return ((HRESULT(WINAPI*)(void*,DWORD))o_qissue)(q,fl); }
static HRESULT WINAPI h_qget(void*q,void*d,DWORD sz,DWORD fl){ HRESULT hr=((HRESULT(WINAPI*)(void*,void*,DWORD,DWORD))o_qget)(q,d,sz,fl);
  if(qtype(q)==9){ if(hr==0){ if(d&&sz>=4){ if(*(DWORD*)d) q_ok1++; else q_ok0++; } } else if(hr==1) q_wait++; } return hr; }
static HRESULT WINAPI h_crq(void*dev,int type,void**pq){ HRESULT hr=((HRESULT(WINAPI*)(void*,int,void**))o_crq)(dev,type,pq);
  if(hr>=0&&pq&&*pq&&type==9){ void**t=*(void***)*pq; q_cre++; vt(t,6,h_qissue,&o_qissue); vt(t,7,h_qget,&o_qget); } return hr; }
typedef HRESULT (WINAPI *createdev_t)(void*,UINT,int,HWND,DWORD,void*,void**);
static createdev_t o_create;
static HRESULT WINAPI h_create(void*d3d,UINT a,int t,HWND w,DWORD fl,void*pp,void**dev){
  HRESULT hr=o_create(d3d,a,t,w,fl,pp,dev);
  if(hr>=0&&dev&&*dev){ void**tab=*(void***)*dev; vt(tab,17,h_present,(void**)&o_present); vt(tab,81,h_dp,&o_dp); vt(tab,82,h_dip,&o_dip); vt(tab,83,h_dpup,&o_dpup); vt(tab,84,h_dipup,&o_dipup); vt(tab,118,h_crq,&o_crq); { char s[120]; snprintf(s,sizeof s,"device cree, Present suivi, drapeaux CreateDevice=0x%lx (FPU_PRESERVE=%d)\r\n",(unsigned long)fl,(int)((fl>>1)&1)); put(s); } }
  return hr; }
static void* (WINAPI *o_d3dcreate)(UINT);
static void* WINAPI h_d3dcreate(UINT v){ void*d=o_d3dcreate(v); if(d){ void**tab=*(void***)d; vt(tab,16,h_create,(void**)&o_create); put("Direct3DCreate9 suivi\r\n"); } return d; }
/* ---- hooks in the import table of the program ---- */
static int iat(HMODULE exe,const char*dll,const char*fn,void*hook,void**old){
  BYTE*b=(BYTE*)exe; IMAGE_NT_HEADERS*nt=(IMAGE_NT_HEADERS*)(b+((IMAGE_DOS_HEADER*)b)->e_lfanew); IMAGE_IMPORT_DESCRIPTOR*d=(IMAGE_IMPORT_DESCRIPTOR*)(b+nt->OptionalHeader.DataDirectory[1].VirtualAddress);
  for(;d->Name;d++){ if(lstrcmpiA((char*)b+d->Name,dll)) continue; IMAGE_THUNK_DATA*n=(IMAGE_THUNK_DATA*)(b+(d->OriginalFirstThunk?d->OriginalFirstThunk:d->FirstThunk)),*t=(IMAGE_THUNK_DATA*)(b+d->FirstThunk);
    for(;n->u1.AddressOfData;n++,t++){ if(n->u1.Ordinal&IMAGE_ORDINAL_FLAG) continue; if(strcmp((char*)((IMAGE_IMPORT_BY_NAME*)(b+n->u1.AddressOfData))->Name,fn)) continue;
      DWORD p; if(!VirtualProtect(&t->u1.Function,4,PAGE_READWRITE,&p)) return 0; *old=(void*)t->u1.Function; t->u1.Function=(DWORD)hook; VirtualProtect(&t->u1.Function,4,p,&p); return 1; } }
  return 0; }
BOOL WINAPI DllMain(HINSTANCE h,DWORD why,void*r){
  if(why==DLL_PROCESS_ATTACH){ char exe[MAX_PATH],f[MAX_PATH],e[16]; GetModuleFileNameA(0,exe,MAX_PATH); DisableThreadLibraryCalls(h);
    if(!strstr(exe,"FirefallClient")) return TRUE;
    HMODULE m=GetModuleHandleA(0); char s[200]; int n=0, sonde=(GetEnvironmentVariableA("A35_SONDE",e,sizeof e)&&e[0]=='1')||GetFileAttributesA("C:\\a35test\\a35-sonde.on")!=INVALID_FILE_ATTRIBUTES;
    if((GetEnvironmentVariableA("A35_SOURIS",e,sizeof e)&&e[0]=='0')||GetFileAttributesA("C:\\a35test\\a35-souris.off")!=INVALID_FILE_ATTRIBUTES) souris=0;   /* switches: variable or file */
    flog=fbin=INVALID_HANDLE_VALUE;
    if(sonde){ snprintf(f,sizeof f,"C:\\a35test\\sonde-%lu.log",GetCurrentProcessId()); flog=CreateFileA(f,GENERIC_WRITE,FILE_SHARE_READ,0,CREATE_ALWAYS,0,0);
      snprintf(f,sizeof f,"C:\\a35test\\images-%lu.bin",GetCurrentProcessId()); fbin=CreateFileA(f,GENERIC_WRITE,FILE_SHARE_READ,0,CREATE_ALWAYS,0,0);
      n+=iat(m,"d3d9.dll","Direct3DCreate9",h_d3dcreate,(void**)&o_d3dcreate);
      n+=iat(m,"WINMM.dll","timeGetTime",h_tgt,(void**)&o_tgt); n+=iat(m,"KERNEL32.dll","QueryPerformanceCounter",h_qpc,(void**)&o_qpc); n+=iat(m,"KERNEL32.dll","GetTickCount",h_tick,(void**)&o_tick);
      n+=iat(m,"KERNEL32.dll","Sleep",h_sleep,(void**)&o_sleep); n+=iat(m,"KERNEL32.dll","WaitForSingleObject",h_wait,(void**)&o_wait); n+=iat(m,"KERNEL32.dll","SetEvent",h_set,(void**)&o_set);
      n+=iat(m,"KERNEL32.dll","PulseEvent",h_pulse,(void**)&o_pulse); n+=iat(m,"KERNEL32.dll","SwitchToThread",h_yield,(void**)&o_yield);
      n+=iat(m,"USER32.dll","GetRawInputData",h_raw,(void**)&o_raw); }
    if(sonde||souris){ n+=iat(m,"USER32.dll","GetCursorPos",h_gcp,(void**)&o_gcp); n+=iat(m,"USER32.dll","SetCursorPos",h_scp,(void**)&o_scp); n+=iat(m,"USER32.dll","ClipCursor",h_clip,(void**)&o_clip); }
    snprintf(s,sizeof s,"a35fix charge : %d crochets, souris virtuelle %d, GetTickCount=%lu ms\r\n",n,souris,GetTickCount()); put(s); }
  return TRUE; }
