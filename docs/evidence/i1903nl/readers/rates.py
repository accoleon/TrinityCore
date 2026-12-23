"""rates.py: what each entry deals the members beside the tank and the tank a creature-second, at +24's measure, per set of gathers: seconds from its first hit to its last."""
import collections as C, replay as R
R.rows(True); V=C.defaultdict(lambda:C.defaultdict(lambda:[0,0,0]))
for f in R.F:
    if f['boss'] or (f['src']=='ref' and not R.clean(f)): continue
    n=f['fight_s'] if f['src']=='ref' else f['o']['fight_s']; k=R.mult(f['level'])/R.mult(24); s=f['src']+(f['spec'][:2] if f['src'] in('nb','mj','ref') else '')+(str(f['level']) if f['src'] in ('nb','mj') else '')
    raw=R.KIT[R.of(f)][0]
    for a,b,e,d,dead in f['life'].values():
        if e in R.SEED: V[e][s][0]+=max(0,min(n,b)-max(0,a))
    for e in {l[2] for l in f['life'].values()}: V[e][s][1]+=f['o_hits'][e]/k; V[e][s][2]+=f['hits'][e]/k/raw
for e in sorted(V):
    if e not in R.SEED: continue
    o=[(s,v) for s,v in sorted(V[e].items()) if v[0]>=15]; T=[sum(v[i] for s,v in o) for i in range(3)]
    if T[0]: print(e,'row others %.0fk tank %.0fk'%(R.SEED[e][1]/1e3,R.SEED[e][0]/1e3),'pooled %.0f s others %.0fk tank %.0fk'%(T[0],T[1]/T[0]/1e3,T[2]/T[0]/1e3),'|',' '.join(f"{s}:{v[0]:.0f}s {v[1]/v[0]/1e3:.0f}k/{v[2]/v[0]/1e3:.0f}k" for s,v in o))
