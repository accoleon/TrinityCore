"""holds.py: +20 snow field: seconds by what held the puller between the first blow of pull 21 and the decision to fetch pull 22 (the last pull.leftover / pull.chain answer in force)"""
from lib import *
A={('qr','aa'):(689,46,97),('qr','ab'):(597,37,96),('qr','ac'):(590,34,53),('qr','ad'):(590,37,100),('qf','aa'):(552,36,85),('qf','ab'):(563,46,146),('qf','ac'):(649,68,128),('qf','ad'):(575,30,81)}
for (s,k),(a,lo,hi) in A.items():
    w=C.Counter(); last=(lo,'(walk)')
    for e in load(s,k)['ev']:
        t=e[0]-a; d=e[4]
        if e[2]!='pull' or t>hi: continue
        r=None
        if e[3]=='leftover': r=d.get('why') if d.get('result') in('refused','not_asked') else d.get('result')
        elif e[3]=='chain': r={'stand':'stand','collapsed':'after stand','collapse_bound':'after stand','begin':'draw'}.get(d.get('result'))
        if r is None: continue
        if t<=lo: last=(lo,r); continue
        w[last[1]]+=t-last[0]; last=(t,r)
    w[last[1]]+=hi-last[0]; print(s,k,f'+{lo}..+{hi}',{x:round(y) for x,y in w.most_common() if y>=1})
