#!/usr/bin/env python3
"""rec.py <out> <item>...: write a hex file for the StableInfo probe.
item: u32:N u16:N u8:N hex:AABB str:text pad:N"""
import sys,struct
b=b''
for a in sys.argv[2:]:
    k,v=a.split(':',1)
    b+={'u32':lambda:struct.pack('<I',int(v,0)),'u16':lambda:struct.pack('<H',int(v,0)),'u8':lambda:bytes([int(v,0)]),
        'hex':lambda:bytes.fromhex(v),'str':lambda:v.encode(),'pad':lambda:bytes(int(v))}[k]()
open(sys.argv[1],'w').write(b.hex())
print(len(b),b.hex())
