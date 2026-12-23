import sys,json,collections as C,statistics as st
sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903nd/tree/docs/evidence/i1903mj/readers'); sys.argv=['x']; import ref, mj
m,r=ref.fight(); pl=r.players(); g=next(i for i,p in pl.items() if p['spec']=='Paladin-Holy')
def show(n,D,H):
    # D,H: (t, amount, crit)
    d=C.defaultdict(list)
    for t,a,c in D: d[round(t*5)].append(a/(2 if c else 1))
    tot=[sum(v) for v in d.values()]; h=[a/(2 if c else 1) for t,a,c in H]
    q=lambda v:[round(x/1e3,1) for x in st.quantiles(v,n=4)] if len(v)>3 else v
    print(n,'bursts',len(d),'targets',round(len(D)/len(d),1),'total dmg',q(tot),'crit',round(100*sum(c for *_,c in D)/len(D)),'heal each',q(h),'heals/burst',round(len(H)/len(d),1))
f=lambda e:(e["timestamp"]/1e3,e.get("amount",0)+e.get("absorbed",0)+e.get("overheal",0),e.get("hitType")==2)
show('log',[f(e) for e in r.events("DamageDone") if e["type"]=="damage" and e.get("sourceID")==g and e["abilityGameID"]==433808],[f(e) for e in r.events("Healing") if e["type"]=="heal" and e.get("sourceID")==g and e["abilityGameID"]==1310389])
for P in mj.load('p',['aa','ac','bb']):
    b=next(k for k,v in P['mem'].items() if v=='Holy'); s=lambda f,i:[(e[0],e[4]['amount'],e[4]['crit']) for e in P['ev'] if e[1]==b and e[2]==f and e[3]=='done' and e[4]['spell']==i]
    show(P['s'],s('damage',433808),s('heal',1310389))
