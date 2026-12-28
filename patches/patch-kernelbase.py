# Wine's 32-bit kernelbase.dll answers like a pure 32-bit Windows (WINEARCH=win32 does not exist on macOS):
# IsWow64Process -> FALSE, GetNativeSystemInfo -> GetSystemInfo. FirefallClient then starts the 32-bit RedHanded.exe.
import sys,struct
f=sys.argv[1]; d=bytearray(open(f,'rb').read()); out=sys.argv[2] if len(sys.argv)>2 else None
pe=struct.unpack_from('<I',d,60)[0]; n=struct.unpack_from('<H',d,pe+6)[0]; o=struct.unpack_from('<H',d,pe+20)[0]; base=struct.unpack_from('<I',d,pe+52)[0]
S=[struct.unpack_from('<IIII',d,pe+24+o+40*i+8) for i in range(n)]
r=lambda v:next(v-va+ro for vs,va,rs,ro in S if va<=v<va+max(vs,rs))
ex=struct.unpack_from('<I',d,pe+24+96)[0]; e=r(ex); nn=struct.unpack_from('<I',d,e+24)[0]; af,an,ao=struct.unpack_from('<III',d,e+28); X={}
for i in range(nn):
    p=r(struct.unpack_from('<I',d,r(an)+4*i)[0]); nm=d[p:d.index(0,p)].decode(); X[nm]=struct.unpack_from('<I',d,r(af)+4*struct.unpack_from('<H',d,r(ao)+2*i)[0])[0]
rel=set(); rv,rz=struct.unpack_from('<II',d,pe+24+96+40); q=r(rv); end=q+rz
while q<end:
    pg,sz=struct.unpack_from('<II',d,q)
    if not sz: break
    for k in range((sz-8)//2):
        w=struct.unpack_from('<H',d,q+8+2*k)[0]
        if w>>12==3: rel.add(pg+(w&4095))
    q+=sz
starts=sorted(set(X.values()))
P={'IsWow64Process':bytes.fromhex('8b44240883200031c040c20800'),'GetNativeSystemInfo':None}
for nm in P:
    v=X[nm]; b=P[nm] or b'\xe9'+struct.pack('<i',X['GetSystemInfo']-(v+5))
    assert not [x for x in rel if v-4<x<v+len(b)] and min(s-v for s in starts if s>v)>=len(b), 'unexpected Wine build: '+nm
    d[r(v):r(v)+len(b)]=b
if out: open(out,'wb').write(d); print('kernelbase.dll ok')
