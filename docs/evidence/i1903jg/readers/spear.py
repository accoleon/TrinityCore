"""spear.py DB:RUN SUFFIX..: every Poison Spear Volley: cast begin, where each member stood at the begin and at the impact, hits; one line a cast"""
import sys; from heart import *; import math
for s in sys.argv[2:]:
    P=party(s)
    if not P: continue
    T=P['T']; pos=C.defaultdict(list)
    for t,g,x,y in c.execute(f"select t,guid,x,y from event where run_id=? and guid in ({P['q']}) and t between ? and ? and x is not null order by t",(r,T,P['end'])): pos[P['M'][g]].append(((t-T)/1000,x,y))
    at=lambda m,t: min(pos[m],key=lambda v:abs(v[0]-t))
    R=rows(P,['damage','timeline','avoid','interrupt']); hit=[(t,m,d) for t,m,f,ty,d,x,y in R if f=='damage' and ty=='taken' and d.get('spell')==1247030]
    seen=set(); beg=[]
    for t,m,f,ty,d,x,y in R:
        if f=='timeline' and ty in('enemy_cast_begin','enemy_cast') and d.get('spell')==1246986:
            u=(d.get('caster_guid') or d.get('source_guid') or d.get('guid'),round(t/3)); 
            if u in seen: continue
            seen.add(u); beg.append((t,ty,d))
    print('\n===',s,P['lv'],len(beg),'casts seen,',len(hit),'hits'); 
    if beg: print('  row',str(beg[0][2])[:400])
    G=[]
    for h in hit:
        if G and h[0]-G[-1][-1][0]<1.5: G[-1].append(h)
        else: G.append([h])
    for g in G:
        t=g[0][0]; n=C.Counter(m for _,m,_ in g); mx={m:d['max_hp'] for _,m,d in g}; am=C.Counter()
        for _,m,d in g: am[m]+=d['health_removed']+d.get('overkill',0)
        mv={m:round(math.dist(at(m,t-2.6)[1:],at(m,t)[1:])) for m in P['M'].values()}
        av=[(round(a-t,1),m,ty,d.get('what') or d.get('result') or '') for a,m,f,ty,d,x,y in R if f=='avoid' and t-3<=a<=t and '1247' in str(d) or f=='avoid' and t-3<=a<=t and '1246986' in str(d)]
        print(f"  {t:.1f} hits "+' '.join(f'{m}x{k}:{100*am[m]/mx[m]:.0f}%{"K" if any(d.get("killed") for _,q,d in g if q==m) else ""}' for m,k in n.items()),'| moved',mv,'| avoid',av[:6])
