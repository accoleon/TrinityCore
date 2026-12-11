import json,sys,statistics as st,collections
d=json.load(open(sys.argv[1]));ev=d['kills'][0]['events']
ev=[e for e in ev if e['source'].startswith('Priest-Discipline')]
dmg=[e for e in ev if e['type']=='damage']
heals=[e for e in ev if e['type']=='heal']
print('damage',collections.Counter(e['ability'] for e in dmg))
by=collections.defaultdict(list)
dt=sorted(e['t_s'] for e in dmg)
for e in dmg:
    # isolated: no other damage within 0.1 s
    if sum(1 for t in dt if abs(t-e['t_s'])<0.1)>1 or e['amount']<=0: continue
    hs=[h for h in heals if 0<=h['t_s']-e['t_s']<=0.08]
    n=len({h['target'] for h in hs})
    pos=sorted(h['amount']/e['amount'] for h in hs if h['amount']>0)
    if pos: by[n].append(pos[-1])
for n in sorted(by): print(n,'targets: best heal/damage median',round(st.median(by[n]),3),'max',round(max(by[n]),3),'n',len(by[n]))
