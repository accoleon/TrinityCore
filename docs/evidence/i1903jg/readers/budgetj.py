"""budgetj.py DB:RUN SUFFIX..: every second of a party from the Sentinel's death (the placement) to Nalorakk's first contact or 600 s, in one class: fight in route pulls 23-25, 26, 27-28 (guide 26-27), Nanea;
recovery after a death or wipe; healer's mana hold; walk and other holds. Medians by key level, all parties and those that pulled him."""
import sys,statistics as st; from heart import *
KEY=['fight 23-25','fight 26','fight 27','fight Nanea','recovery','healer hold','walk and rest']; O={20:[],24:[]}
for s in sys.argv[2:]:
    try: P=party(s)
    except StopIteration: continue
    if not P: continue
    n=int(min(600,(P['end']-P['T'])/1000)); R=rows(P,['damage','pull','recovery','death','wipe']); sp={}; ct={}
    for t,m,f,ty,d,x,y in R:
        if f=='pull' and ty=='engaged' and d.get('guid'): sp[d['guid']]=d.get('spawn_id')
        if f=='damage' and ty in('done','white','pet_white','taken'):
            u=d.get('source_guid' if ty=='taken' else 'target_guid') or ''; e=d.get('source_entry' if ty=='taken' else 'target_entry')
            if e in NM and e not in(272074,246404): ct.setdefault(u,[]).append(t)
    cls=[None]*(n+1); f0=min((v[0] for v in ct.values()),default=0)
    for u,v in ct.items():
        p=PK.get(sp.get(u)); k='fight 23-25' if p in(23,24,25) else 'fight 26' if p==26 else 'fight 27' if p in(27,28) else 'fight Nanea' if p==29 else None
        if not k: continue
        for a,b in zip(v,v[1:]+[v[-1]]):
            if b-a<=8:
                for i in range(int(a),min(n,int(b))+1): cls[i]=max(cls[i] or '',k)
    def span(a,z,k):
        o=None
        for t,m,f,ty,d,x,y in R+[(n,'','','',{},0,0)]:
            if o is None and a(f,ty,d): o=t
            elif o is not None and (z(f,ty,d) or t==n and not f):
                for i in range(int(o),min(n,int(t))+1): cls[i]=cls[i] or k
                o=None
    span(lambda f,t,d:(f,t)==('recovery','start'),lambda f,t,d:(f,t)==('recovery','resume'),'recovery')
    span(lambda f,t,d:(f,t)==('pull','healer_hold') and d.get('result')=='held',lambda f,t,d:(f,t)==('pull','healer_hold') and d.get('result')!='held','healer hold')
    q=C.Counter(c or 'walk and rest' for c in cls[:n]); dd=sum(1 for t,m,f,ty,d,x,y in R if (f,ty)==('death','died') and t<=n); w=sum(1 for t,m,f,ty,d,x,y in R if f=='wipe' and d.get('result')=='detected' and t<=n)
    O[P['lv']].append((s,n,bool(P['na']) and (P['na']-P['T'])/1000<=600,q,dd,w,round(n-f0)))
print('party  sec pulled | from the first contact | '+' | '.join(KEY)+' | deaths wipes')
for lv in(20,24):
    for s,n,p,q,dd,w,fc in O[lv]: print(f"{s} +{lv} {n:4d} {'yes' if p else 'no ':<3} | {fc:4d} | "+' | '.join(f'{q[k]:>4d}' for k in KEY)+f' | {dd} {w}')
    if O[lv]: print(f'median +{lv} ({sum(p for _,_,p,*_ in O[lv])} of {len(O[lv])} pulled) {st.median(x[1] for x in O[lv]):.0f} | {st.median(x[6] for x in O[lv]):.0f} | '+' | '.join(f'{st.median(x[3][k] for x in O[lv]):.0f}' for k in KEY)+f" | {st.median(x[4] for x in O[lv])} {sum(x[5] for x in O[lv])} in all")
print('reference +24 280 yes | 248 | fight 23-25 16 (one Warbringer, dropped) | fight 27 115 (with Nanea from +158) | Nanea 97 | walk 27+12, rest 10 | 0 0')
