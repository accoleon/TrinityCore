"""Starvation Effigies: how far from the tank they are first hit, seconds until the tank holds within 5 and 8 yd, the walk; ours with the lane's rows."""
import sys; sys.path.insert(0,'/tmp/gu')
from lib import *
F=[r for r in pickle.load(open('/tmp/gu/refs.pkl','rb')) if r['e']==245567]; O=[r for r in pickle.load(open('/tmp/gu/dist.pkl','rb')) if r['e']==245567]
def reach(r,y): return next((i for i,a in enumerate(r['ser']) if a and a[0]<=y),None)
def walked(r,i):
    q=[a for a in r['ser'][:i+1] if a]; return sum(math.hypot(b[3]-a[3],b[4]-a[4]) for a,b in zip(q,q[1:]))
def rep(tag,Q):
    for lo,hi in((0,8),(8,15),(15,30),(30,200)):
        q=[r for r in Q if r['ser'] and r['ser'][0] and lo<=r['ser'][0][0]<hi]
        if not q: continue
        a5=[reach(r,5) for r in q]; a8=[reach(r,8) for r in q]
        print('  %-24s first %3d-%3d yd n %3d life %5s | within 8: %2d of %2d after %s s | within 5: %2d after %s s, walk %s yd'%(tag,lo,hi,len(q),med([r['end']-r['first'] for r in q]),sum(x is not None for x in a8),len(q),med([x for x in a8 if x is not None]),sum(x is not None for x in a5),med([x for x in a5 if x is not None]),med([walked(r,x) for r,x in zip(q,a5) if x is not None])))
rep('refs',F); L={}
for n in PARTIES:
    o=load(n); L[n]=o; o.td=[(t,0) for t,g in o.deaths if g==o.tank]; o.rv=[(t,1) for t,g,k,x,y,p in o.ev if k=='death/revived' and g==o.tank]
    o.party=C.Counter(); o.al=sorted([(t,-1) for t,g in o.deaths]+[(t,1) for t,g,k,x,y,p in o.ev if k=='death/revived'])
def tank_alive(o,t):
    z=[a for a in sorted(o.td+o.rv) if a[0]<=t]; return not z or z[-1][1]==1
ok=[];wipe=[]
for r in O:
    o=L[r['p']]; dead=sum(d for t,d in o.al if t<=r['first']+5); (ok if tank_alive(o,r['first']+8) and dead>=-2 else wipe).append(r)
for lv in(20,24): rep('ours +%d, tank alive'%lv,[r for r in ok if level(r['p'])==lv])
print('with the tank or three members dead:',len(wipe))
print('\nours, tank alive, over 8 yd for 6 s or more:')
for r in ok:
    out=[a for a in r['ser'] if a and a[0]>8]
    if len(out)<6: continue
    o=L[r['p']]; low=int(r['g'].rsplit('-',1)[1],16)
    S=[(round(t-r['first']),p['result'],round(p.get('creature_yd',0) or 0)) for t,p in o.stand if r['first']-3<=t<=r['end'] and p.get('entry')==245567 or r['first']-3<=t<=r['end'] and p['result'] in('ground_step','ground_none')][:8]
    G=C.Counter(p['gate'] for t,p,u in o.rows if r['first']<=t<=r['end']); casts=sum(1 for t,b,p in o.casts[(245567,low)] if not b)
    print(r['p'],low,'at %.0f life %.0f'%(r['first'],r['end']-r['first']),'killed' if r['dead'] else 'NOT killed','casts',casts,'yd',[round(a[0]) if a else None for a in r['ser'][:40:3]],S,dict(G))
