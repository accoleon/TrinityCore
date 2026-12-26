"""pack.py FILE.sqlite...: the other abilities that fall together with the bleed at a member that is no tank: size of a blow (before and after reductions, share of maximum health), blows a party, and the
seconds in which Feast of Misery and the bleed hold one member at once, with the member's health there."""
from dives import *
AB={1241214:'Earth Bolt',1238725:'Feast of Misery',1297699:'Rotten Supplies'}
def row(n,L):
    print(n)
    for a,nme in AB.items():
        q=[(x[7],x[5]+x[6],x[9],x[1],x[0],id(K)) for K in L for x in K['taken'] if x[4]==a and K['members'][x[1]][2]!='tank' and x[9] and x[0]<=K['end'] and x[5]+x[6]]
        if not q: print('  ',nme,'none');continue
        m=lambda v,f=.5:sorted(v)[int(f*(len(v)-1))];by=C.defaultdict(list)
        for _,_,_,g,t,k in q: by[k,g].append(t)
        gap=[b-a for v in by.values() for a,b in zip(sorted(v),sorted(v)[1:]) if b-a<8]
        print(f"   {nme}: {len(q)/len(L):.1f} a party; before reductions {m([x[0] for x in q])/1e3:.0f}k, after {m([x[1] for x in q])/1e3:.0f}k = {m([x[1]/x[2] for x in q]):.0%} of maximum (p90 {m([x[1]/x[2] for x in q],.9):.0%}); again on the same member after {m(gap) if gap else 0:.1f} s")
    both=0;low=[];worst=[]
    for K in L:
        F=C.defaultdict(set);B=C.defaultdict(set)
        for x in K['taken']:
            if x[0]>K['end'] or K['members'][x[1]][2]=='tank': continue
            if x[4]==1238725: F[x[1]].add(int(x[0]))
            if x[4]==BLEED: B[x[1]].add(int(x[0]))
        for g in F:
            for s in F[g]&B[g]:
                both+=1;p=near(K,g,s+.9);low.append(p[3]/p[4] if p and p[4] else 1)
    print(f"   seconds with both on one member {both/len(L):.1f} a party; health there median {sorted(low)[len(low)//2]:.0%}, p10 {sorted(low)[len(low)//10]:.0%}" if low else '   never both')
A=[log(r) for r in RUNS if r not in('22759760','27702609')];row('logs +20 to +22',[K for K in A if 20<=K['level']<=22]);row('log 22980036 (+21)',[K for K in A if K['route']=='22980036'])
for f in sys.argv[1:]:
    for r in('blood','log-22980036'): row(pathlib.Path(f).stem+' '+r,[K for K in keys(f) if K['route']==r])
