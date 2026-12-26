"""sum.py PKL...: per key the first fight, the walk between, the second fight up to its last creature's death or Loa Speaker Nanea's pull, both together with the walk, and Nanea's fight."""
import pickle,sys,statistics as S
rows=[]
for f in sys.argv[1:]:
    d=pickle.load(open(f,'rb')); cr=list(d['cr'].values()); a=d['a']
    n=[x for x in cr if x['name']=='Loa Speaker Nanea']
    if not n: continue
    n0,n1=n[0]['first'],max(x['last'] for x in n)
    ok=lambda x:not x['name'].endswith('Totem') and x['name'] not in('Loa Speaker Nanea',)
    one=[x for x in cr if ok(x) and x['first']<n0]; one.sort(key=lambda x:x['first'])
    # the first pull: creatures engaged before every creature engaged so far is dead
    g=[[]]; end=None
    for x in one:
        if end is not None and x['first']>end+2: g.append([])
        g[-1].append(x); end=max(end or 0,x['dead'] or x['last'])
    p1,p2=g[0],[x for h in g[1:] for x in h]
    e1=max(x['dead'] or x['last'] for x in p1); s2=min(x['first'] for x in p2); e2=max(x['dead'] or x['last'] for x in p2)
    r=(d['name'][-3:],e1-p1[0]['first'],s2-e1,e2-s2,e2-p1[0]['first'],n1-n0,len(d['deaths'])); rows.append(r)
    print('%-4s stairs %5.1f walk %4.1f causeway %5.1f together %5.1f Nanea %5.1f deaths %d'%r)
print('median stairs %.1f walk %.1f causeway %.1f together %.1f Nanea %.1f'%tuple(S.median(r[i] for r in rows) for i in range(1,6)), ' worst together %.1f Nanea %.1f'%(max(r[4] for r in rows),max(r[5] for r in rows)),' without a death',sum(1 for r in rows if not r[6]),'of',len(rows))
