"""effects.py DB START_MS SECONDS: the corrected effects at the staged dummies. Blood: Vampiric Strike's heal, The Blood is Life's heal beside its eruption, Death Strike's heal over
the damage of the 5 s before it (lost; lost and absorbed; the same without the own Blood Shield), share of the damage taken covered. Holy: Beacon of the Savior's absorbs, Forge's Reckoning
against Avenging Wrath, Awakening, the Omnium Folio's heal rune."""
import sqlite3,json,sys,collections as C,statistics as st
c=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); a=int(sys.argv[2]); b=a+int(sys.argv[3])*1000; n=dict(c.execute("select guid,name from bot"))
E=C.defaultdict(list)
for g,t,k,p in c.execute("select guid,t,feature||'.'||type,payload from event where t between ? and ? order by t,id",(a,b)): E[g].append((t/1000,k,json.loads(p)))
med=lambda v:st.median(v) if v else float('nan')
for g,ev in sorted(E.items(),key=lambda x:n.get(x[0],'')):
    m=n.get(g,'')
    if m.startswith('Kedrel'):
        H=C.defaultdict(list); D=C.defaultdict(list); T=[]
        for t,k,d in ev:
            if k=='heal.done': H[d['spell']].append((t,d['amount'],d.get('crit'),d))
            if k=='damage.done': D[d['spell']].append((t,d['amount']))
            if k=='damage.taken': T.append((t,d['damage'],d.get('absorbed',0),d))
        v=H[434422]; e=D[434246]; h=H[434273]; print('==',m,'Vampiric Strike heal',len(v),'critical',sum(bool(x[2]) for x in v),'| eruption hits',len(e),'heals 434273',len(h),'median %.0fk / %.0fk'%(med([x[1] for x in e])/1e3,med([x[1] for x in h])/1e3))
        r=[]
        for t,x,cr,d in H[45470]:
            w=[y for y in T if t-5<=y[0]<=t]; r.append((x/1e3,sum(y[1] for y in w)/1e3,sum(y[1]+y[2] for y in w)/1e3))
        print('   Death Strike heals',len(r),'median %.0fk; lost before %.0fk; lost and absorbed %.0fk'%tuple(med([x[i] for x in r]) for i in range(3)) if r else '')
        s=sum(y[1]+y[2] for y in T); 
        if s: print('   taken %.1fM, absorbed %.2f, Death Strike %.2f'%(s/1e6,sum(y[2] for y in T)/s,sum(x[1] for x in H[45470])/s), 'last taken row',{k:v for k,v in T[-1][3].items() if 'abs' in k or 'shield' in k})
    if m.startswith('Braevw'):
        K=C.defaultdict(list); H=C.defaultdict(list); O=C.Counter()
        for t,k,d in ev:
            if k in('rotation.cast_verified','rotation.cast_unverified','rotation.cast'): K[d.get('spell')].append(t)
            if k in('heal.done','damage.done'): H[d['spell']].append((t,d['amount']))
            if 'absorb' in k or 'aura' in k: O[k,d.get('spell')]+=1
        aw=K[31884]+K[216331]; q=[t for t,_ in H[447258]]; inside=sum(any(0<=t-x<=21 for x in aw) for t in q)
        print('==',m,'Avenging Wrath',len(set(map(round,aw))),'| Forge\'s Reckoning hits',len(q),'inside',inside,'| Sacred Word 447246',len(H[447246]),'| heal rune 1263002',len(H[1263002]),'| events',{k:v for k,v in O.items() if k[1] in(1245369,1244893,414193,1287770,434255)})
print(C.Counter(k for ev in E.values() for _,k,_ in ev).most_common(18))
