"""levels.py LOGS.pkl OURS.pkl: at every press of a defensive, external and group cooldown: presses a minute of fight, the presser's health (externals: the target's; group: the lowest member's),
the loss of the 3 s before, 3 s and 8 s after (percent of maximum health; group: the party's sum), the single heaviest blow within 3 s, and where health would stand after the 3 s."""
import pickle,sys,statistics as S,collections as C
A=pickle.load(open(sys.argv[1],'rb')); B=pickle.load(open(sys.argv[2],'rb')); 
def side(R,sel):
    fight=C.Counter(); rows=C.defaultdict(list)
    for h,o in R:
        if not sel(h): continue
        for m,s in h['spec'].items(): fight[s]+=h['fight']/60
        for r in o: rows[r['spec'],r['n'],r['k']].append(r)
    return fight,rows
q=lambda v:'/'.join(f'{x:.0f}' for x in (S.quantiles(v,n=4) if len(v)>1 else v*3))
S1=[('logs',side(A,lambda h:1))]+[(p,side(B,lambda h,p=p:h['name'].startswith(p))) for p in('uq','ul','vi')]
keys=sorted({k for _,(f,r) in S1 for k in r if k[0] in('paladin holy','warrior arms','deathknight blood','rogue subtlety','shaman elemental')})
print('columns: a minute, n | quartiles of health, 3 s before, 3 s after, 8 s after, heaviest blow in 3 s | share of presses with health after 3 s <=10, 11..35, 36..60, >60 | health<=50')
for k in keys:
    print(k)
    for n,(f,r) in S1:
        v=r.get(k)
        if not v: continue
        hp=[(x['thp'] if x['thp'] is not None else x['low'] if x['k'].startswith('group') else x['hp']) for x in v]
        af=[h-(x['l3']/(5 if x['k'].startswith('group') else 1)) for h,x in zip(hp,v)]; N=len(v)
        b=[sum(a<=10 for a in af),sum(10<a<=35 for a in af),sum(35<a<=60 for a in af),sum(a>60 for a in af)]
        print(f"   {n:5}{N/max(1e-9,f[k[0]]):.2f} n{N:4} | {q(hp):12} {q([x['b3'] for x in v]):13} {q([x['l3'] for x in v]):13} {q([x['l8'] for x in v]):13} {q([x['g1'] for x in v]):10} | {' '.join(f'{x/N:.2f}' for x in b)} | {sum(h<=50 for h in hp)/N:.2f}")
