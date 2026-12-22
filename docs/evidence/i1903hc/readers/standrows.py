"""standrows.py DB RUN: every gather up to The Hoardmonger: size, joiners named, the stand's patrol rows, where the stand was, and which patrol Spirit began its fight inside it and when."""
import sqlite3,json,sys,collections as C
c=sqlite3.connect("file:%s?mode=ro"%sys.argv[1],uri=True);n=dict(c.execute("select guid,name from bot"));K={};G=C.defaultdict(list);tot=C.Counter()
for t,g,f,ty,p in c.execute("select t,guid,feature,type,payload from event where run_id=? and ((feature='run' and type='keystone') or (feature='pull' and type in('chain','capacity','engaged'))) order by t",(int(sys.argv[2]),)):
    if g not in n:continue
    s=n[g][-2:];d=json.loads(p)
    if ty=='keystone':
        if d['result']=='running':K.setdefault(s,(t,d['level']))
        continue
    if s not in K:continue
    a=(t-K[s][0])/1000
    if a>1100:continue
    if ty=='capacity' and d['result']=='decide':G[s].append(dict(at=a,n=d['chosen'],b=d['beside'],r=d['route_pulls'],why=d['reason'],pat=d['patrols'],kill=d['proj_kill_s'],sp='',st=[],met=[]))
    if not G[s]:continue
    x=G[s][-1]
    if ty=='chain' and d['result'] in('stand_patrol','stand_patrol_none'):x['st'].append((d['result'][6:],d['kind'],round(d['from_x']),round(d['from_y']),'moved %.0f'%d['moved_yd'],'at %.0f s'%d['patrol_sec'],d['spawn_id'],d['tested']))
    if ty=='chain' and d['result']=='stand':x['sp']='(%.0f,%.0f) %s'%(d['x'],d['y'],d['kind'])
    if ty=='engaged' and d['entry']==245855 and not d['in_pack']:x['met'].append((d['spawn_id'],round(a-x['at'])))
for s in sorted(G,key=lambda s:(K[s][1],s)):
    print(s,'+%d'%K[s][1])
    for x in G[s]:print('   %4.0f s %2d+%d %-11s pulls %-28s kill %4.0f stand %s patrols "%s" %s met %s'%(x['at'],x['n'],x['b'],x['why'],x['r'],x['kill'],x['sp'],x['pat'],x['st'],x['met']))
