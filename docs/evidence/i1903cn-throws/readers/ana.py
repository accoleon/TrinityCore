import sqlite3,sys,json,collections,statistics as st,pickle,os
DEF={ "Goug":[108271],"Brae":[498,403876,642,633],"Teth":[31224,1966,5277,185311],"Gelv":[118038,184364,23920,97462,202168],"Kedr":[]}
CD={403876:498}
SP=1234734
def channels(db,run=4,logf=None):
    q=sqlite3.connect(f"file:{db}?mode=ro",uri=True)
    units={i:n for i,n in q.execute("select id,name from unit")}
    boss=[i for i,n,e in q.execute("select id,name,entry from unit where entry=241812")]
    ev=[tuple(map(int,l.split())) for l in open(logf)]
    keys=q.execute("select id,instance_id,started_ms from keystone_run where run_id=?",(run,)).fetchall()
    # offset
    first=collections.defaultdict(list)
    for t,i in q.execute(f"select t,instance_id from creature_sample where run_id=? and spell=1234233 and unit in ({','.join(map(str,boss))}) order by t",(run,)):
        if not first[i] or t-first[i][-1][-1]>6000: first[i].append([t])
        first[i][-1].append(t)
    base=None; diffs=[]
    for i,L in first.items():
        E=[g for g,j,r in ev if j==i and r==0]
        L2=[x[0] for x in L]
        if len(E)==len(L2): diffs+=[a-b for a,b in zip(L2,E)]
    off=min(diffs); 
    if '-v' in sys.argv: print(db,len(diffs),min(diffs),max(diffs))
    out=[]
    for kid,i,s in keys:
        mem=dict(q.execute("select guid,substr(name,1,4) from keystone_member where keystone_run=?",(kid,)))
        for g0,j,r in ev:
            if j!=i or r: continue
            t0=g0+off
            out.append(dict(q=q,db=db,run=run,kid=kid,inst=i,s=s,t0=t0,mem=mem,units=units))
    return out
def hp_at(q,run,g,t):
    r=q.execute("select t,hp,max_hp from member_sample where run_id=? and guid=? and t<=? and t>? order by t desc limit 1",(run,g,t,t-1500)).fetchone()
    d=q.execute("select t,hp,max_hp,damage from damage_taken where run_id=? and guid=? and t<=? and t>? order by t desc,id desc limit 1",(run,g,t,t-1500)).fetchone()
    if d and (not r or d[0]>=r[0]): return 100*(d[1] or 0)/d[2]
    return 100*r[1]/r[2] if r else None
def pot(q,run,g,s,t):
    u=[(tt,json.loads(p)) for tt,p in q.execute("select t,payload from event_row where run_id=? and guid=? and feature='consumable' and type='used' and t<? ",(run,g,t))]
    u=[tt for tt,p in u if p.get("category") in("heal_potion","mana_potion")]
    n=[tt for tt,p in q.execute("select t,payload from event_row where run_id=? and guid=? and feature='consumable' and type='none' and t between ? and ?",(run,g,t-60000,t+60000)) if json.loads(p).get("category")=="heal_potion" and json.loads(p).get("why")=="cooldown"]
    return (not u or t-u[-1]>=300000), (round((t-u[-1])/1000) if u else None), bool(n)
def ready(q,run,g,t):
    """own defensives ready at t: latest snapshot of defensive_hit.ready, then aura applies since."""
    r=q.execute("select t,payload from event_row where run_id=? and guid=? and type='defensive_hit' and t<=? order by t desc limit 1",(run,g,t)).fetchone()
    a=q.execute("select t,payload from event_row where run_id=? and guid=? and type='defensive_hit' and t>? order by t limit 1",(run,g,t)).fetchone()
    res={}
    if r:
        own=(json.loads(r[1]).get("ready")or{}).get("own") or []
        for sp,inms,st_ in own: res[sp]=r[0]+inms<=t
        for sp in res:
            for x in (sp,{498:403876}.get(sp)):
                if x and q.execute("select 1 from member_aura where run_id=? and guid=? and spell=? and what=0 and t>? and t<=?",(run,g,x,r[0]-inms*0,t)).fetchone(): res[sp]=False
    return [k for k,v in res.items() if v]
