# 32-bit d3d9.dll of DXVK-Kegworks 1.10.4-async. With DXVK_ASYNC=1, a draw whose shader is not ready is skipped: the UI flickers.
# Fix: draws WITHOUT a depth test (UI, full-screen effects) wait for their shader; the 3D scene stays async.
# Usage: patch-d3d9-ui.py in.dll out.dll
import sys,struct
d=bytearray(open(sys.argv[1],'rb').read()); u=lambda f,o:struct.unpack_from(f,d,o)[0]
pe=u('<I',60); n=u('<H',pe+6); o=u('<H',pe+20); S=[struct.unpack_from('<IIII',d,pe+24+o+40*i+8) for i in range(n)]
r=lambda v:next(v-va+ro for vs,va,rs,ro in S if va<=v<va+max(vs,rs))
T=S[0][1]; CALL,GET,CAVE=T+0x9fb9f,T+0xd34d0,T+0xa0770   # the call, getPipelineHandle, an unused function that holds the new code
if d[r(CALL)]!=0xe8 or u('<i',r(CALL)+1)!=GET-(CALL+5) or d[r(CAVE):r(CAVE)+6]!=bytes.fromhex('8b8124080000'): sys.exit('STOP: other d3d9.dll version')
s=bytearray.fromhex('8b442404' 'f6403c01' '7508' 'c744240c00000000')   # no depth test in this pipeline state? then async = false
s+=b'\xe9'+struct.pack('<i',GET-(CAVE+len(s)+5))
rel=set(); q=r(u('<I',pe+24+96+40)); end=q+u('<I',pe+24+96+44)
while q<end:
    pg,sz=struct.unpack_from('<II',d,q)
    if not sz: break
    rel|={pg+(w&4095) for w in struct.unpack_from('<%dH'%((sz-8)//2),d,q+8) if w>>12==3}; q+=sz
if [x for x in rel if CAVE-4<x<CAVE+len(s) or CALL-4<x<CALL+5]: sys.exit('STOP: unexpected relocation in d3d9.dll')
d[r(CAVE):r(CAVE)+len(s)]=s; struct.pack_into('<i',d,r(CALL)+1,CAVE-(CALL+5))
open(sys.argv[2],'wb').write(d); print('d3d9.dll ok')
