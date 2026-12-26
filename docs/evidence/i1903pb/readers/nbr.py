"""Cryo Surge ticks on neighbours against the bearer's aura: nbr.py DB:RUN [route prefix]. For each tick: bearer's role, seconds since the aura came, aura's length,
whether a dispel of it was ordered, the neighbour's walk in the second before; then what the plan said (dispel events)."""
import json,sqlite3,sys,math
from collections import Counter,defaultdict as D
a=sys.argv[1]; rtp=sys.argv[2] if len(sys.argv)>2 else 'blood'; p,run=a.rsplit(':',1); run=int(run)
c=sqlite3.connect(f'file:{p}?mode=ro',uri=True)
since=Counter(); length=Counter(); how=Counter(); bearer=Counter(); role=Counter(); moved=Counter(); apps=0; ln=[]; tickless=0
def pos(g,t):
    r=c.execute('select x/100.0,y/100.0 from member_sample where run_id=? and guid=? and t<=? order by t desc limit 1',(run,g,t)).fetchone(); return r
for k,i,s,rt in c.execute('select id,instance_id,started_ms,route from keystone_run where run_id=?',(run,)).fetchall():
    if not rt.startswith(rtp): continue
    M={g:(sp,ro) for g,sp,ro in c.execute('select guid,spec,role from keystone_member where keystone_run=?',(k,))}
    app={}
    for t,ty,pl in c.execute("select t,type,payload from event_row where run_id=? and instance_id=? and feature='dispel' and type in ('applied','ended') order by id",(run,i)):
        d=json.loads(pl)
        if d.get('aura')!=1239860: continue
        if ty=='applied': app[d['app']]=[t,t+10000,d['target_guid'],'?']
        elif d['app'] in app: app[d['app']][1]=t; app[d['app']][3]=str(d.get('how') or d.get('by') or d.get('result') or d.get('reason'))
    apps+=len(app); ln+=[(x[1]-x[0])/1000 for x in app.values()]
    for t,g in c.execute('select t,guid from damage_taken where run_id=? and instance_id=? and spell=1239871',(run,i)).fetchall():
        L=[x for x in app.values() if x[0]-300<=t<=x[1]+300]
        if any(x[2]==g for x in L) or not L: 
            if not L: how['no aura found']+=1
            continue
        P=pos(g,t); x=min(L,key=lambda x:math.dist(P,pos(x[2],t) or (9e9,0)))
        since[min(int((t-x[0])/500)/2,6)]+=1; length[min(int((x[1]-x[0])/1000),10)]+=1; bearer[M[x[2]]]+=1; role[M[g]]+=1
        q=pos(g,t-1000); moved['walked' if math.dist(P,q)>1.5 else 'stood']+=1
ln.sort(); print(a,rtp,'auras',apps,'length median %.1f p90 %.1f'%(ln[len(ln)//2],ln[int(len(ln)*.9)]),'over 1.5 s:',sum(x>1.5 for x in ln))
for n,x in (('tick s after aura',since),('aura length s',length),('bearer',bearer),('neighbour',role),('neighbour',moved),('',how)): print('  ',n,sorted(x.items(),key=lambda v:str(v[0])))
