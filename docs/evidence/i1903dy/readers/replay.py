"""The logged Feast of Misery spikes of the non-tank members replayed with the changed answers. A member's health is its logged
health plus what the change would have kept (capped at its maximum); a logged death is averted when it stays above 0 through the
killing tick and the ticks that would have followed, with no healing counted after the logged death."""
import collections
from cmp import *
CB={'Warrior':.93,'Rogue':.85,'Shaman':.775,'Druid':.875}
OWN={'Warrior':[(.66,120)],'Rogue':[(.8,15)],'Shaman':[(.56,120)],'Druid':[(.68,60),(.33,180)]}
BARRIER=331134
O=[x for x in norm_ours() if x['cls']!='Monk']
P=collections.defaultdict(list)
for x in O: P[(x['set'],x['run'],x['party'])].append(x)
def spans(xs):
    out=[]
    for t in sorted({x['t0'] for x in xs}):
        if not out or t-out[-1]>4000: out.append(t)
    return out
def run(sel,reflect,vessel,own):
    dead=saved=n=0; low=[]; cov=collections.Counter()
    for k,xs in P.items():
        if not sel(k): continue
        F=spans(xs); vat=-10**12; ready=collections.defaultdict(lambda:-10**12); V=set(); prev=-10**12
        for t in F:
            if vessel and t-vat>=120000: vat=t; V.add(t)
        for t in F:
            for x in [x for x in xs if abs(x['t0']-t)<=4000]:
                c=x['cls']; M=BASE[c]; ticks=[(tt,p) for tt,p,a,b in x['r']['dmg'] if p['spell']==1238725 and p['original'] and tt>=x['t0']-300 and tt<=x['t0']+5000]
                if not ticks: continue
                n+=1; per=sum(p['original'] for _,p in ticks)/len(ticks); f=1.0
                if reflect and c=='Warrior' and t-prev>=24000: f*=.8; cov['reflect']+=1
                if own and per/309333/CB[c]>=.75:
                    for i,(m,cd) in enumerate(OWN[c]):
                        if t-ready[(x['g'],i)]>=cd*1000: f*=m; ready[(x['g'],i)]=t; cov[c]+=1; break
                pool=BARRIER if any(abs(t-v)<100 for v in V) else 0
                S=0; lowest=1; killed=False; ok=True; k5=0
                for tt,p,a,b in x['r']['dmg']:
                    if tt<x['t0']-300 or tt>x['t0']+5300: continue
                    hit=p['health_removed']+p['overkill']
                    if p['spell']==1238725 and p['original']:
                        k5+=1; new=hit*f; ab=min(pool,new*.5); pool-=ab; S+=hit-(new-ab)
                    h=min(p['max_hp'] or M,p['hp']+S-(p['overkill'] if p['killed'] else 0)); lowest=min(lowest,h/M); S=max(0,min(S,(p['max_hp'] or M)-p['hp']))if not p['killed'] else S
                    if p['killed']:
                        killed=True; left=max(0,5-k5)
                        for _ in range(left):
                            new=per*f; ab=min(pool,new*.5); pool-=ab; h-=new-ab
                        ok=h>0; lowest=min(lowest,h/M); break
                dead+=killed; saved+=killed and ok; low.append(max(0,lowest))
            prev=t
    low.sort(); return n,dead,dead-saved,round(low[len(low)//2],2),round(low[len(low)//10],2),dict(cov)
if __name__=='__main__':
    for lab,sel in (('i1903dd, df, dn',lambda k:True),('i1903dn (the current projection)',lambda k:k[0]=='dn')):
        print(lab)
        for name,a in (('as logged',(0,0,0)),('Spell Reflection at each Feast',(1,0,0)),('Soulcoiler Ritual Vessel ahead of a Feast, 120 s cooldown',(0,1,0)),
                       ('one own defensive per Feast when ready',(0,0,1)),('all three',(1,1,1))):
            n,d,left,med,p10,cov=run(sel,*a); print(f'  {name:58} spikes {n} deaths {d} -> {left}  lowest health median {med} p10 {p10}  {cov}')
