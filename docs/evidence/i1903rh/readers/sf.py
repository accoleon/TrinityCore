import pickle,collections,statistics as st
X=pickle.load(open('norm.pkl','rb'))
from plan import role
from q1 import fold
from q1b import gains
from norm import bell
# after every own cure (Stoneform): stacks stepped on by the same member within 14 s after it, seconds borne after it
tot=collections.Counter()
for q in X:
    F=fold(q); g=[(t,m if q['src']=='log' else role(m)) for t,m,_ in gains(q)]
    if q['src']=='log':
        ev=[]
        for o in pickle.load(open('ref24.pkl','rb')):
            if not q['id'].startswith(o['code'][:4]): continue
            for e in o['ev']['Buffs/F']:
                if e['abilityGameID']==65116 and e['type']=='applybuff' and e.get('targetID') in o['spec']:
                    m={'Elemental':'Elem','Subtlety':'Subt'}.get(o['spec'][e['targetID']],o['spec'][e['targetID']]); ev.append(((e['timestamp']-o['a'])/1000,m))
    else: ev=[(d[0],d[3]) for d in q['D'] if d[2]==20594]
    r=[]
    for t,m in ev:
        if t<0: continue
        c=next((c for c in F if c['m']==m and c['s']<=t+.05 and abs(c['e']-t)<.3),None)
        before=sum(1 for x in g if x[1]==m and t-13<x[0]<=t+.05); after=sum(1 for x in g if x[1]==m and t<x[0]<=t+13)
        borne=sum(d['e']-d['s'] for d in F if d['m']==m and t<d['s']<t+13)
        k=q['src'],m=='Blood'; tot[k,'n']+=1; tot[k,'before']+=before; tot[k,'after']+=after; tot[k,'borne']+=borne; tot[k,'none']+= c is None
        r.append(f"{m[:2]}{t:.0f}:{before}/{after}{'' if c else '!'}")
    print(q['id'],[round(b) for b in bell(q)],' '.join(r))
for k in sorted({k[0] for k in tot}): print(k,{x:round(tot[k,x]/tot[k,'n'],2) for x in('n','before','after','borne','none')},tot[k,'n'])
