# Awesomium.dll 1.7.1 (unpacked first with 'upx -d'): wait for the web page process up to 15 s instead of 800 ms.
# Under Wine it needs about 0.8-0.9 s, the game gave up and the page had no 'Red5' object: empty vendors (F-0667).
# --wine: adds the 'Wine builtin DLL' mark, so Wine can load it from WINEDLLPATH and the game folder stays untouched.
import sys
d=bytearray(open(sys.argv[1],'rb').read()); a=bytes.fromhex('c7460820030000')
n=d.count(a); assert n==1, f'pattern found {n} times: other Awesomium version?'
i=d.index(a); d[i+3:i+7]=(15000).to_bytes(4,'little')
if '--wine' in sys.argv:
    assert int.from_bytes(d[60:64],'little')>=0x60; d[0x40:0x60]=b'Wine builtin DLL'.ljust(32,b'\0')
open(sys.argv[2],'wb').write(d); print('awesomium.dll ok')
