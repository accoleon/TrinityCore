"""Share of the casts of an ability with an own aura up, log against ours; the largest differences. state.py DB ROUTE SPEC [KEYS]"""
from aur import *
db,r,spec=sys.argv[1:4]; keys=sys.argv[4].split(',') if len(sys.argv)>4 else None
def tab(P):
    n=C.Counter(); u=C.defaultdict(C.Counter)
    for s,au in P:
        A={i:[(x[0],x[1]) for x in sp] for i,sp in au.items()}
        seen=set()
        for c in s.casts:
            if c[1]!=spec or not 0<=c[0]<620 or (round(c[0],1),c[2]) in seen: continue
            seen.add((round(c[0],1),c[2])); k=SPELLS.name(c[2]); n[k]+=1
            for i,sp in A.items():
                if any(a<=c[0]-.15 and z>=c[0]-.15 for a,z in sp): u[k][SPELLS.name(i)]+=1
    return n,u
O=[o for o in load_ours(db,r) if not keys or o.name in keys]
ln,lu=tab([(load_ref(r),ref_au(r)[spec])]); on,ou=tab([(o,our_au(db,o)[spec]) for o in O])
allnames=set().union(*[set(x) for x in ou.values()])&set().union(*[set(x) for x in lu.values()])
rows=[]
for k in ln:
    if ln[k]<6 or on[k]<4*1: continue
    for a in allnames:
        p,q=min(1,lu[k][a]/ln[k]),min(1,ou[k][a]/on[k])
        if abs(p-q)>=.25 and max(p,q)>=.6: rows.append((abs(p-q)*ln[k],k,a,p,q))
print(r,spec,'casts log/ours a key:',', '.join(f'{k} {ln[k]}/{on[k]/len(O):.0f}' for k,_ in ln.most_common(16)))
for w,k,a,p,q in sorted(rows,reverse=True)[:34]: print(f'  {k[:24]:24} with {a[:30]:30} log {p:.2f} ours {q:.2f}')
