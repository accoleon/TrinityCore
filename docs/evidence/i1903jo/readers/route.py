"""route.py DB: ordinary map, newest run: by instance the seconds from its keystone's start at which each route pull began, forces, deaths (s, member), end of route pull 12 = the first later route pull's start"""
import sqlite3,json,sys,collections as C
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); run=int(sys.argv[2]) if len(sys.argv)>2 else c.execute('select max(run_id) from run').fetchone()[0]
I=C.defaultdict(lambda:{'rp':{},'d':[],'f':[],'k':None,'n':'','w':[]}); B=dict(c.execute('select guid,name from bot'))
last=c.execute('select max(t) from event where run_id=?',(run,)).fetchone()[0]
g2i={}
for t,f,k,p,g,i in c.execute("select t,feature,type,payload,guid,0 from event where run_id=? and ((feature='pull' and type in('route_pull','capacity')) or (feature='run' and type like 'keystone%') or (feature='death' and type='died') or type='wipe' or feature='forces') order by t",(run,)):
    d=json.loads(p); i=d.get('instance_id'); nm=B.get(g,'')[-2:]
    if nm and i: g2i[i]=nm
    i=nm or g2i.get(i)
    if not i: continue
    o=I[i]
    if g and g in B and not o['n']: o['n']=B[g][-2:]
    if k in('keystone','keystone_start') and o['k'] is None: o['k']=t
    if k=='route_pull': o['rp'].setdefault(d['route_pull'],t)
    if k=='died': o['d'].append((t,B.get(g,'?')[:-2]))
    if d.get('forces') is not None or f=='forces' and d.get('have') is not None: o['f'].append((t,d.get('forces') if d.get('forces') is not None else d['have']))
    if k=='wipe': o['w'].append(t)
for i,o in sorted(I.items(),key=lambda z:z[1]['n']):
    z=o['k'] or min(o['rp'].values(),default=0); s=lambda t: round((t-z)/1000)
    print(o['n'],'inst',i,'now',s(last),'route pulls',{a:s(b) for a,b in sorted(o['rp'].items(),key=lambda q:q[1])},'forces',max((f for _,f in o['f']),default=None),'deaths',[(s(t),m) for t,m in o['d']],'wipes',[s(t) for t in o['w']])
