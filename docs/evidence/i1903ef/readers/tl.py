import sqlite3,json,collections,pickle
S=pickle.load(open('state.pkl','rb'))
for d in ('dn','df'):
    c=sqlite3.connect(f'{d}.sqlite')
    q="run_id in (%s)"%('3' if d=='dn' else '2,3')
    E=collections.defaultdict(list); n=0; ex=[]
    for r,t,p in c.execute(f"select run_id,t,payload from event where {q} and feature='timeline' and type='entry' and payload like '%:1238687,%' order by t"):
        p=json.loads(p); E[p['state']].append((p['source'],p['due_ms'],p['land_ms'],p.get('deadly'),p['shape'],p['channeled'])); 
        if len(ex)<6: ex.append((r,t,p))
    for s,L in E.items():
        print(d,s,len(L),collections.Counter((a[0],a[4],a[5]) for a in L).most_common(5),'due quantiles',[sorted(a[1] for a in L)[int(len(L)*z)] for z in(.1,.5,.9)],'land',[sorted(a[2] for a in L)[int(len(L)*z)] for z in(.1,.5,.9)])
    for e in ex[:3]: print(e)
    L=[json.loads(p) for p, in c.execute(f"select payload from event where {q} and feature='heal' and type='enemy_timer' and payload like '%:1238687,%'")]
    print('enemy_timer',len(L),[sorted(x['cast_ms'] for x in L)[int(len(L)*z)] for z in(.1,.5,.9)] if L else '', L[0] if L else '')
