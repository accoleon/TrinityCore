# The Stagger pool of the recorded stands under the old and the new Purifying Brew rule: the recorded staggered hits flow in, the pool drains
# over 10 s, a brew clears half; charges from the recharge (12.8 s, two charges) and the recorded cooldown cuts are taken as equal for both rules.
from split import *
import sqlite3
b="/tmp/nn/w/nn"; O=pickle.load(open(b+'.pk','rb')); db=sqlite3.connect(b+'.sqlite'); MX=1288000.
def run(inp,rule,T0,T1,rec,box):
    pool=0.;ch=2.;t=T0;i=0;log=[];peak=0;lost=0.;hot=0;used=False;gcd=0
    while t<T1:
        while i<len(inp) and inp[i][0]<=t: pool+=inp[i][1]; i+=1
        tick=pool/20; pool-=tick; lost+=tick; peak=max(peak,tick); hot+=tick>.12*MX
        ch=min(2.,ch+.5/rec)
        if rule(pool/MX,ch) and ch>=1 and t-gcd>=1.: pool*=.5; ch-=1; log.append(round(t)); gcd=t
        if ch<1 and not used and t>=box: ch=2.; used=True
        t+=.5
    return 100*peak/MX,lost/MX,hot*.5,log
old=lambda p,c:p>0.02; new=lambda p,c:p>=1. or (p>=.6 and c>=2)
for o in O:
    if "Monk-Brewmaster" not in o['members'].values(): continue
    m=next(g for g,s in o['members'].items() if s=="Monk-Brewmaster"); a=stack0(o['hits']); s0=o['start']
    q=[((t-s0)/1000-a,x) for t,x in db.execute("select t,staggered from damage_taken where guid=? and staggered>0 and t between ? and ? order by t",(m,s0+a*1000-12000,s0+a*1000+60000))]
    n=len([c for c in o['casts'] if c[1]==m and nm(c[2])=='Purifying Brew' and a<=c[0]<a+60])
    for lab,r in(('old',old),('new',new)):
        # recharge in effect, cuts included, that gives the recorded number of brews under the old rule
        p=min((abs(len(run(q,old,-12,60,x/10,9)[3])-n),x/10) for x in range(50,130,5))[1]
        k,l,h,c=run(q,r,-12,60,p,9 if lab=='old' else 0)
        print(o['label'],lab,'recharge used %.1f s, tick peak %.1f%% of max health, pool drained %.1f max healths, seconds above 12%%: %.1f'%(p,k,l,h),'brews',c)
