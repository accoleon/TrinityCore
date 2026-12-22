"""totemlife.py DIR DB:RUN SUFFIX..: each Volatile Totem 272074 of the first fight: seconds from its cast's end to its death, who struck it, seconds from its summon until the first strike; the dealers' nearest yards to it"""
import sys
D=sys.argv.pop(1); sys.path.insert(0,D+'/r'); from heart import *
import statistics as st
F=[];K=[];H=C.Counter()
for s in sys.argv[2:]:
    P=party(s)
    if not P: continue
    P['end']+=300e3 if not P['na'] else 0; Q=rows(P,['damage','death'])
    cast=[(t-P['T'])/1e3 for t,p in c.execute("select t,payload from event where run_id=? and feature='timeline' and type='enemy_cast' and t between ? and ? and payload like '%\"spell\":1309925,%'",(r,P['T'],P['end'])) if json.loads(p)['instance_id']==P['inst']]
    T=C.defaultdict(dict)
    for t,m,f,ty,d,x,y in Q:
        if f=='damage' and ty=='done' and d.get('target_entry')==272074:
            z=T[d['target_guid']]; z.setdefault('a',t); z.setdefault('who',C.Counter())[m]+=d['amount']
            if d['killed']: z['k']=t; z['by']=m
        if f=='damage' and ty=='taken' and d.get('source_entry')==272074: T[d['source_guid']].setdefault('h',set()).add(round(t,1))
    dd=[t for t,m,f,ty,d,x,y in Q if f=='death' and ty=='died']
    for c0 in cast:
        g=[z for u,z in T.items() if z.get('a') and 0<=z['a']-c0<28]
        g.sort(key=lambda z:z.get('k',999)); al=5-sum(1 for t in dd if c0-60<t<c0)
        print(f"{s} +{P['lv']} cast {c0:.0f} alive~{al}: "+' | '.join(f"first strike {z['a']-c0:.1f} dead {z.get('k',c0+99)-c0:.1f} by {z.get('by')} ({dict((m[:2],round(v/1e3)) for m,v in z['who'].items())}) ticks {len(z.get('h',()))}" for z in g))
        F+=[z['a']-c0 for z in g]; K.append([z.get('k',c0+99)-c0 for z in g])
for i in range(3): v=sorted(k[i] for k in K if len(k)>i); print(i+1,'th totem dead after',[round(x,1) for x in v],'median',round(st.median(v),1))
