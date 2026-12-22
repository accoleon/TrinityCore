"""Hops of a `use` link refused because the bot was in combat: replayed with the rule 'nothing attacks it, no enemy it fights within 40 yd'.
The enemies' places are not logged: they are taken to be where the party's living members outside 100 yd fight; a hit on the bot itself between the hop and its end is an attack."""
import pickle,json,collections,math,sec
T=collections.Counter(); S=collections.Counter(); lost=[]; near=collections.Counter()
for s in('dd','df','dg','dn'):
    for P in pickle.load(open(f'p_{s}.pkl','rb')):
        F=sorted(P['fight']); import bisect
        for ro in P['mem']:
            X=[(t,json.loads(pl)) for t,r,f,ty,pl in P['ev'] if r==ro and f=='navlink' and ty=='cross']
            first=None
            for t,d in X:
                if d['result']=='timed_out' and 'combat' in (d.get('use_fail') or ''):
                    h=t-45000; hit=any(r[1]==ro and h<=r[0]<=t and r[3] for r in P['taken'])
                    mine=sec.interp(P['pos'][ro],h); D=[math.dist(p[:2],mine[:2]) for m in P['mem'] if m!=ro for p in[sec.interp(P['pos'][m],h)] if p] if mine else []
                    far=[x for x in D if x>40]
                    T[ro]+=1
                    ok=not hit
                    if ok: near[ro]+=1
                    if ok and first is None: first=h
                elif d['result']=='crossed' and first is not None:
                    i=bisect.bisect_left(F,first); j=bisect.bisect_left(F,t)
                    sec_f=len({x//1000 for x in F[i:j]}); S[ro]+=(t-first)/1000-6; lost.append((ro,(t-first)/1000-6,sec_f)); first=None
            if first is not None: S[ro+' never crossed after']+=1
for ro in('healer','tank','feral','arms','outlaw'):
    L=sorted(x[1] for x in lost if x[0]==ro); F=sum(x[2] for x in lost if x[0]==ro)
    print(f"{ro:7s} refused 45 s waits {T[ro]:3d}, the rule uses the object in {near[ro]:3d}; waits joined to their crossing {len(L)}: median {L[len(L)//2] if L else 0:.0f} s, longest {max(L,default=0):.0f} s, sum {sum(L):.0f} s, of them with the party fighting {F} s; never crossed {S[ro+' never crossed after']}")
