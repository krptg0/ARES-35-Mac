# SIO_ADDRESS_LIST_QUERY: do not count adapters without an address (0.0.0.0). The game's buffer holds 11, a Mac has about 30.
import sys
d=bytearray(open(sys.argv[1],'rb').read())
for a,b in ((bytes.fromhex('80b8b0010000018b0083daff'),bytes.fromhex('80b8b0010000318b0083daff')),(bytes.fromhex('80bbb001000000744a'),bytes.fromhex('80bbb001000030764a'))):
    assert d.count(a)==1; i=d.index(a); d[i:i+len(a)]=b
open(sys.argv[2],'wb').write(d); print('ws2_32.dll ok')
