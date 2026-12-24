#!/usr/bin/env python3
"""raw.py <label> key=value...: resend a hand-built SMSG_PET_SPELLS_MESSAGE body.
fam spec time cmd flag react; bar=e,e,.. (default the bear's); sp=spell:type,..; bw=32|64 bar width; hdr=<hex put before the counts>; tail=<hex>"""
import sys,struct,subprocess,os
W='/home/accoleon/wowmidnight/stacks/active/i2090a/logs/worldserver/'
k=dict(a.split('=',1) for a in sys.argv[2:])
g=lambda n,d:int(str(k.get(n,d)),0)
e=lambda s:[int(a.split(':')[0])|int(a.split(':')[1],16)<<24 for a in s.split(',') if a]
bar=e(k.get('bar','2:7,1:7,0:7,94019:1,61684:c1,16827:c1,2649:c1,2:6,1:6,0:6'))
b=struct.pack('<HHIBBB',g('fam',4),g('spec',0),g('time',0),g('cmd',1),g('flag',0),g('react',1))
b+=b''.join(struct.pack('<Q' if k.get('bw')=='64' else '<I',x) for x in bar)
b+=bytes.fromhex(k.get('hdr',''))
sp=e(k.get('sp','17253:c1,16827:c1'))
b+=struct.pack('<III',len(sp),0,0)+b''.join(struct.pack('<I',x) for x in sp)+bytes.fromhex(k.get('tail',''))
open(W+'petraw','w').write(b.hex())
subprocess.run(['bash','/home/accoleon/wowmidnight/stacks/active/i2090a/send.sh',sys.argv[1],'tail: '+' '.join(sys.argv[2:])])
os.remove(W+'petraw')
subprocess.run(['bash','/home/accoleon/wowmidnight/stacks/active/i2090a/sl.sh'])
