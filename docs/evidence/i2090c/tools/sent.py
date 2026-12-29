#!/usr/bin/env python3
"""sent.py: every SMSG_PET_SPELLS_MESSAGE of World.pkt decoded as 18 buttons, 3 counts, the arrays; last N with an argument"""
import sys,struct,os
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import pkt
ps=[p for p in pkt.read('/home/accoleon/wowmidnight/stacks/active/i2090c/logs/worldserver/World.pkt') if p[3]=='SMSG_PET_SPELLS_MESSAGE']
for di,cid,t,n,b in ps[-int(sys.argv[1]) if len(sys.argv)>1 else 0:]:
    g=2+bin(b[0]).count('1')+bin(b[1]).count('1'); h=struct.unpack_from('<HHIBBB',b,g); o=g+11
    if len(b)<o+84: print(f'conn {cid} t={t} {len(b)} bytes: short'); continue
    w=struct.unpack_from('<21I',b,o); o+=84; f=lambda x:f'{x&0xffffff}:{x>>24:x}'
    a=struct.unpack_from(f'<{w[18]}I',b,o); o+=4*w[18]; c=[]
    for _ in range(w[19]): c.append(struct.unpack_from('<iiifH',b,o)); o+=18
    o+=13*w[20]
    print(f"conn {cid} t={t} {len(b)} bytes read to {o}: head {h} buttons {' '.join(map(f,w[:18]))} | {w[18]} actions {' '.join(map(f,a))} | {w[19]} cooldowns {c} | {w[20]} charges")
