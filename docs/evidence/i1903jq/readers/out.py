"""out.py RUN - the dealers' seconds out of reach in a fight: stretches of 2 s and more without a strike while the party strikes 2+ creatures and the member lives, by the lane that holds it, and each ground's escapes"""
import sys; from lib import *
if __name__!="__main__": sys.argv=["x",None]
P=load(sys.argv[1]) if sys.argv[1] else {}; R=load("ref")
def stretches(G,p,k):
    t=sorted(x[0] for x in p['dmg'] if x[1]==k); act={s for s in G['act'] if G['S']['Brewmaster'][s] and not G['dead'](k,s)}
    for a,b in zip(t,t[1:]):
        if b-a>=2.5:
            v=sum(1 for s in range(int(a)+1,int(b)) if s in act)
            if v>=2: yield a,b,v
if P: G=grid(R["ref"]); print('reference, 743 s:',{k:(sum(x[2] for x in L),len(L)) for k in MEL for L in [list(stretches(G,R['ref'],k))]})
for lv in(20,24) if P else ():
    K=C.Counter(); n=C.Counter(); T=0; Z=C.Counter(); zn=C.Counter(); zl=C.defaultdict(list); m=C.Counter(); per=C.Counter(); grd=C.defaultdict(C.Counter)
    for s,p in P.items():
        if p['level']!=lv: continue
        G=grid(p); T+=1; m['s']+=len(G['act'])
        for k in MEL:
            rows=[r for r in p['rows'] if r[1]==k]; ts=[r[0] for r in rows]
            for a,b,v in stretches(G,p,k):
                ev=rows[bisect.bisect_left(ts,a-.5):bisect.bisect_right(ts,b)]
                T_=[(q[2],q[3]) for q in ev]; own=C.Counter()
                for kk,d in T_:
                    if kk=='owner.release': own[d['owner']]+=min(d.get('held_ms',0)/1000,b-a)
                hz=[d for kk,d in T_ if kk=='avoid.hazard' and d.get('what') in('ground','front_arc')]
                if any(kk.startswith('shelter') for kk,d in T_): c='shelter'
                elif hz and own['hazard']>.25*(b-a): c='hazard'
                elif any(kk=='target.threat_hold' for kk,d in T_): c='threat hold'
                elif own: c='lane '+max(own,key=own.get)
                elif hz: c='hazard'
                else: c='walk/no lane'
                K[c]+=v; n[c]+=1; per[k]+=v
                if c=='hazard':
                    d=hz[0]; q=d.get('spell') or d.get('source'); Z[q,d['what']]+=v; zn[q,d['what']]+=1; grd[q,d['what']]['relaxed' if d.get('hold_relaxed') else 'in reach' if d['victim_yd']<=d['limit_yd'] else 'other']+=1
                    zl[q,d['what']].append((own['hazard'],b-a))
    print(f'\n{sys.argv[1]} +{lv}: {sum(K.values())/T:.0f} s a party in {m["s"]/T:.0f} s;',dict(per),', '.join(f'{c} {v} s/{n[c]}' for c,v in K.most_common(14)))
    for q,v in Z.most_common(14): print(f'    {q}: {v} s in {zn[q]}; first spot {dict(grd[q])}; median lane {st.median(x[0] for x in zl[q]):.1f} s of a {st.median(x[1] for x in zl[q]):.1f} s stretch')
