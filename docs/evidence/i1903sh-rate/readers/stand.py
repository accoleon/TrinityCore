"""Damage of one spec in the T seconds after each Shadow Blades-like anchor spell, by ability: log and every key. stand.py DB ROUTE SPEC ANCHOR T [first N anchors]"""
from aur import *
db,route,spec,anc,T_=sys.argv[1:6]; anc=int(anc); T_=float(T_); n=int(sys.argv[6]) if len(sys.argv)>6 else 9
nm=lambda i:SPELLS.name(i) if i else 'Melee'
for lab,s in [('log',load_ref(route))]+[(o.name,o) for o in load_ours(db,route)]:
    N=struck(s)
    for t0 in [c[0] for c in s.casts if c[1]==spec and c[2]==anc and 0<=c[0]<W][:n]:
        D=C.Counter(); K=C.Counter(); H=C.Counter()
        for d in s.dmg:
            if d[1]==spec and t0-1<=d[0]<t0+T_: D[nm(d[2])]+=d[3]
        for c in s.casts:
            if c[1]==spec and t0-1<=c[0]<t0+T_: K[nm(c[2])]+=1
        tg=C.defaultdict(set)
        for d in s.dmg: tg[int(d[0])].add(d[4])
        ns=[len(tg[x]) for x in range(int(t0),int(t0+T_))]
        party=sum(d[3] for d in s.dmg if t0-1<=d[0]<t0+T_)
        print(f'{lab} {t0:5.0f}: {sum(D.values())/1e6:5.1f} M (party {party/1e6:.0f}), creatures {sum(ns)/len(ns):.1f} |',' '.join(f'{k} {v/1e6:.1f}/{K[k]}' for k,v in D.most_common(9)))
