"""offwhy.py RUN: each left-out creature group a party fought in blocks 5 and 6 (spawn 12195022-075 off the route): when, how long, who was first struck or struck by it, how it was engaged (`pull.engaged`), whether a way pull or forces pull named it (`pull.approach` way_pull / `pull.route_pull` added), and the fight it fell into"""
import sys, budget as B, sqlite3, json, collections as C
run=sys.argv[1]; db,r,pk={'7':('run7','5','r7-5'),'8':('run8','6','r8-6')}[run]
B.DB,B.RUN,B.PK=f'{B.W}/{db}.sqlite',r,f'{B.W}/pk/{pk}.pkl'
PS=B.load(); c=sqlite3.connect(f'file:{B.DB}?mode=ro',uri=True); N=dict(c.execute('select guid,name from bot')); K0={}
G={**{k:'022-024' for k in (22,23,24)},**{k:'031-035' for k in range(31,36)},**{k:'036-038' for k in(36,37,38)},39:'039-040',40:'039-040',**{k:'053-055' for k in(53,54,55)},**{k:'062-064' for k in(62,63,64)},**{k:'066-068' for k in(66,67,68)},69:'069-070',70:'069-070',73:'073',74:'074-075',75:'074-075',76:'076',18:'018',**{k:'025-030' for k in range(25,31)}}
for t,g,p in c.execute("select t,guid,payload from event where run_id=? and feature='run' and type='keystone' order by t",(r,)):
    if json.loads(p)['result']=='running': K0.setdefault(N[g][-2:],t)
for P in PS:
    t0=K0[P['s']]; q=','.join(str(g) for g,x in N.items() if x[-2:]==P['s']); E={}
    for t,g,p in c.execute(f"select t,guid,payload from event where run_id=? and guid in ({q}) and feature='pull' and type='engaged' and t>=? order by t",(r,t0)):
        d=json.loads(p); E[d['guid']]=((t-t0)/1000,N[g][:4],d)
    W=[((t-t0)/1000,ty,json.loads(p)) for t,ty,p in c.execute(f"select t,type,payload from event where run_id=? and guid in ({q}) and feature='pull' and type in('approach','route_pull','chain','add') and t>=? order by t",(r,t0))]
    S=C.defaultdict(list)
    for a,b,u,e in P['L']:
        if u in E and P['hp'][u]>1e6:
            k=G.get(E[u][2].get('spawn_id',0)-12195000)
            if k: S[k].append((a,b,u))
    for k,v in sorted(S.items(),key=lambda x:min(x[1])):
        a=min(x[0] for x in v); b=max(x[1] for x in v); u=min(v)[2]; e=E[u]; sp={E[x[2]][2]['spawn_id'] for x in v}
        n=[(round(t),d.get('result') or 'route_pull',('added' if d.get('added') else '') ) for t,ty,d in W if a-25<t<a+3 and (ty=='approach' and d['result'] in('way_pull','way_pull_unfit','taken_along') or ty=='route_pull' and (d.get('spawn_id') in sp) or ty=='chain' and d['result'] in('begin','way_pull'))]
        d={x:y for x,y in e[2].items() if x not in('guid','name','instance_id','group','x','y','z')}
        print(P['s'],P['lv'],k,f"{a:.0f}-{b:.0f} ({b-a:.0f} s, {len(set(x[2] for x in v))})",'first',e[1],str(d)[:230],n)
