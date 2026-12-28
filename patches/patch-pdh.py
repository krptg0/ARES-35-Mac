# Wine 10's pdh.dll has no PdhExpandWildCardPathHA; RedHanded's crash report calls it and crashes.
# Point that export at PdhExpandWildCardPathA. Usage: patch-pdh.py in.dll out.dll
import sys,struct
d=bytearray(open(sys.argv[1],'rb').read()); pe=struct.unpack_from('<I',d,60)[0]
n=struct.unpack_from('<H',d,pe+6)[0]; o=struct.unpack_from('<H',d,pe+20)[0]; m=struct.unpack_from('<H',d,pe+24)[0]
S=[struct.unpack_from('<IIII',d,pe+24+o+40*i+8) for i in range(n)]
r=lambda v:next(v-va+ro for vs,va,rs,ro in S if va<=v<va+max(vs,rs))
e=r(struct.unpack_from('<I',d,pe+24+(112 if m==0x20b else 96))[0]); nn,af,an,ao=struct.unpack_from('<4I',d,e+24); slot={}
for k in range(nn):
    p=r(struct.unpack_from('<I',d,r(an)+4*k)[0]); slot[d[p:d.index(0,p)].decode()]=r(af)+4*struct.unpack_from('<H',d,r(ao)+2*k)[0]
d[slot['PdhExpandWildCardPathHA']:slot['PdhExpandWildCardPathHA']+4]=d[slot['PdhExpandWildCardPathA']:slot['PdhExpandWildCardPathA']+4]
if d[0x40:0x50]==b'Wine builtin DLL': d[0x40:0x50]=b'Wine patched DLL'
open(sys.argv[2],'wb').write(d); print('pdh.dll ok')
