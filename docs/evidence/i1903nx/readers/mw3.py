from lib import *
q=lambda v:[round(x) for x in S.quantiles(v,n=10)[::2]] if len(v)>3 else v
for rid in ('26968381','22980036','26976463','27177711','26582959','26019547','27217303','27263458'):
    r,end=ref(rid); A,ab=r.master(); pl=r.players(); t=next(i for i,p in pl.items() if p['role']=='tank')
    name={i:p['spec'] for i,p in pl.items()}
    cur=C.defaultdict(list); ev=[]
    try: B=list(r.events('Buffs','Enemies',hi_s=(400 if rid=='22980036' else None)))
    except Exception as x: print(rid,str(x)[:90]); continue
    for e in B:
        if e['abilityGameID']==1238053: ev.append((round(r.fs(e['timestamp'])),e['type'],e.get('stack'),(e['targetID'],e.get('targetInstance'))))
    print('\n',rid,sorted(name.values()),C.Counter((x[1],x[2]) for x in ev).most_common(12))
    # uptime & fight end reasons
    st={};dur=C.Counter();rem=[]
    for x,ty,s,g in ev:
        if g in st: dur[st[g][1]]+=x-st[g][0]
        if ty=='removebuff': rem.append((x,g,x-st[g][0] if g in st else None,st.get(g,(0,0))[1])); st.pop(g,None)
        else: st[g]=(x,s or (st[g][1] if ty=='refreshbuff' and g in st else 1))
    print('  seconds at stacks',dict(dur),'removals',len(rem))
    cs=C.Counter(ab.get(e['abilityGameID']) for e in r.events('Casts') if e['type']=='cast' and e['abilityGameID'] in(5938,2908,115078,19801,30449,374346,2649,8921))
    print('  casts',cs); print('  removed (stacks held, seconds held)',[(b,d2) for _,_,d2,b in rem]); print('  timeline',[(x,ty.replace('buff',''),s2,g) for x,ty,s2,g in ev if ty!='refreshbuff'][:40])
    from bisect import bisect_left
    C2=[(r.fs(e['timestamp']),e['abilityGameID'],e.get('sourceID'),(e.get('targetID'),e.get('targetInstance'))) for e in r.events('Casts') if e['type']=='cast']
    c=C.Counter()
    for x,g,d,s in rem:
        near=[(name.get(z[2]),ab.get(z[1])) for z in C2 if abs(z[0]-x)<1 and z[1] in(5938,2908,19801,374346)]
        c[tuple(near[:1])]+=1
    print('  removal beside',c)
