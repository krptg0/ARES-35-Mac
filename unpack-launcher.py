# unpack-launcher.py ARES-35-Setup.exe folder : extracts the "ARES-35 Launcher" folder embedded in the host's installer
import sys,zipfile,io,os
d=open(sys.argv[1],'rb').read(); out=sys.argv[2]; p=0
while (e:=d.find(b'PK\5\6',p))>=0:
    p=e+4; s=e-int.from_bytes(d[e+12:e+16],'little')-int.from_bytes(d[e+16:e+20],'little')
    if s<0: continue
    try: z=zipfile.ZipFile(io.BytesIO(d[s:e+22]))
    except zipfile.BadZipFile: continue
    hit=[i.filename for i in z.infolist() if i.filename.endswith('ARES35-Launcher.ps1')]
    if not hit: continue
    root=hit[0][:-len('ARES35-Launcher.ps1')]; o=os.path.realpath(out)
    for i in z.infolist():
        if i.is_dir() or not i.filename.startswith(root): continue
        t=os.path.realpath(os.path.join(o,i.filename[len(root):])); assert t.startswith(o+os.sep)
        os.makedirs(os.path.dirname(t),exist_ok=True); open(t,'wb').write(z.read(i))
    print('launcher unpacked'); sys.exit(0)
sys.exit('no launcher found in this file')
