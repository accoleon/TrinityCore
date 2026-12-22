"""stall.py DB RUN [PREFIXES]: per party of an ordinary-map wave: seconds its tank's walks answered hold, the ends of carries with no way round, route pulls 12 to 14 and The Hoardmonger's pull (s from the keystone), deaths and wipes before it"""
import sqlite3,json,sys,collections as C
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); run=int(sys.argv[2]); pre=sys.argv[3] if len(sys.argv)>3 else ''
B=dict(c.execute('select guid,name from bot')); O=C.defaultdict(lambda:dict(k=None,h=C.Counter(),n=[],rp={},boss=None,d=[],w=[],last=0,lv=None,open=None,win=None,start=None))
for t,g,f,y,p in c.execute("select t,guid,feature,type,payload from event where run_id=? and ((feature='carry' and type='round' and payload like '%\"hold\"%') or (feature='pull' and type in('route_pull','carry','pull','engaged')) or (feature='run' and type like 'keystone%') or feature='wipe' or (feature='death' and type='died') or feature='encounter') order by t,id",(run,)):
    n=B.get(g); 
    if not n: continue
    s=n[-2:]
    if pre and s[0] not in pre: continue
    o=O[s]; d=json.loads(p); r=lambda:round((t-o['k'])/1000) if o['k'] else None
    if f=='run' and o['k'] is None and y in('keystone','keystone_start'): o['k']=t
    if d.get('level') and f=='run': o['lv']=d['level']
    if y=='round' and n.startswith('Viad'): o['h'][d['nearest_spawn']]+=1
    if y=='carry' and d.get('result')=='no_way_round': o['n'].append((r(),d['route_pulls'],d['blockers']))
    if y=='route_pull': o['rp'].setdefault(d['route_pull'],r())
    if y=='engaged' and d.get('entry')==241812 and o['boss'] is None: o['boss']=r()
    if y=='died' and o['boss'] is None: o['d'].append((r(),n[:4]))
    if f=='wipe' and d.get('result')=='detected' and o['boss'] is None: o['w'].append(r())
last=c.execute('select max(t) from event where run_id=?',(run,)).fetchone()[0]
for s,o in sorted(O.items()):
    print(s,'+%s'%o['lv'],'hold rows',sum(o['h'].values()),dict(o['h']),'| no way round',o['n'],'| route pulls',{a:o['rp'].get(a) for a in(11,12,13,14)},'| Hoardmonger',o['boss'],'| deaths before',o['d'],'wipes',o['w'],'| last',round((last-(o['k'] or last))/1000))
