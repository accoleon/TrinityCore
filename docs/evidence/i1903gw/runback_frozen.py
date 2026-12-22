"""For each wipe outside a boss with a run-back hold: the end of the hold and the largest distance from the revival point to a home of the wiped fight's creatures that were alive (SPAWNS: `SELECT guid,id,position_x,position_y FROM creature WHERE map=2825`, tab separated),
and the walk home (8 yd a second from the last hit) still left when the first member stood up, of the homes over 170 yd from it.
usage: runback_frozen.py DB RUN SPAWNS"""
import sqlite3,sys,json,collections,math,subprocess
db,run=sys.argv[1],int(sys.argv[2]); c=sqlite3.connect(f"file:{db}?mode=ro",uri=True); n=dict(c.execute("select guid,name from bot"))
home={}
for l in open(sys.argv[3]).read().splitlines()[1:]:
    a=l.split('\t'); home[int(a[0])]=(float(a[2]),float(a[3]))
ev=[(t,g,f,ty,json.loads(p),x,y) for t,g,f,ty,p,x,y in c.execute("select t,guid,feature,type,payload,x,y from event where run_id=? and feature in('recovery','wipe') order by t",(run,))]
spawn=collections.defaultdict(dict)
for t,p in c.execute("select t,payload from event where run_id=? and feature='pull' and type='engaged'",(run,)):
    q=json.loads(p)
    if q['spawn_id']: spawn[q['instance_id']][q['guid']]=q['spawn_id']
gm=collections.defaultdict(set)
for t,g,f,ty,p,x,y in ev:
    if ty=='call': gm[p['instance_id']].add(g)
for t0,g0,f,ty,p,x,y in ev:
    if ty!='wipe' or p.get('result')!='detected': continue
    i=p['instance_id']; nxt=min([e[0] for e in ev if e[3]=='wipe' and e[4].get('result')=='detected' and e[4]['instance_id']==i and e[0]>t0],default=9e18)
    hs=[e for e in ev if e[3]=='wipe_hold' and e[4]['instance_id']==i and t0<e[0]<nxt]; he=[e for e in ev if e[3]=='wipe_hold_end' and e[4]['instance_id']==i and t0<e[0]<nxt]
    if not hs: continue
    st=(hs[0][5],hs[0][6]); L={}
    for m in gm[i]:
        for tt,ty2,pl in c.execute("select t,type,payload from event where guid=? and t between ? and ? and subsystem='Combat' and feature='damage' and type in('taken','done')",(m,t0-120000,hs[0][0])):
            q=json.loads(pl); u=(q.get('target_guid') if ty2=='done' else q.get('source_guid')) or ''
            if u in spawn[i]: l=L.setdefault(u,[0,0]); l[0]=max(l[0],tt); l[1]|=bool(q.get('killed')) and ty2=='done'
    al=[spawn[i][u] for u,l in L.items() if not l[1] and l[0]>t0-60000]
    d=sorted((round(math.dist(st,home[s])),s) for s in al if s in home)
    dt=[(tt,x_,y_) for m in gm[i] for tt,x_,y_ in c.execute("select t,x,y from event where guid=? and t between ? and ? and subsystem='Combat' and feature='damage' and type='taken' order by t desc limit 1",(m,t0-60000,hs[0][0]))]
    if dt:
        td,px,py=max(dt); far=[(round(math.dist((px,py),home[s])/8-(hs[0][0]-td)/1e3),round(math.dist(st,home[s])),s) for _,s in d if math.dist(st,home[s])>170]
    dead=[e for e in ev if e[3]=='call' and e[4]['all_dead'] and e[4]['instance_id']==i and t0<=e[0]<nxt]
    print(n[min(gm[i])][-2:],'boss' if p['encounter'] else 'pack','| all dead at',round((dead[0][0]-t0)/1e3) if dead else '-','| hold from %d to %d s after the wipe'%((hs[0][0]-t0)/1e3,(he[0][4]['since_wipe_s'] if he else -1)),'| farthest home yd',d[-1] if d else '-','of',len(d),'| walk home left at the release, s (homes over 170 yd):',max(far)[0] if dt and far else '-')
