"""check.py ARCHIVE: per party of the wave: the stairs, Nalorakk's fight, deaths inside the key, the longest update inside the key; every press of a plan-named cooldown on the pack before
Nalorakk that is not back at its first step, and the first window's presses."""
import sqlite3,sys,json,collections as C,statistics as S,subprocess
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); NAL=246404
def med(v): return round(S.median(v),1) if v else None
R=[]
for k,run,inst,a,b,res in c.execute('select id,run_id,instance_id,started_ms,ended_ms,result from keystone_run order by started_ms').fetchall():
    mem=dict(c.execute('select guid,name from keystone_member where keystone_run=?',(k,))); sp=dict(c.execute('select guid,spec from keystone_member where keystone_run=?',(k,))); G=','.join(map(str,mem)); lab=next(iter(mem.values()))[-2:]; b=b or c.execute('select max(t) from member_sample').fetchone()[0]
    cc=c.execute('select u.entry,u.name,x.begin_ms,x.end_ms,x.end_by,x.unit from creature_combat x join unit u on u.id=x.unit where x.run_id=? and x.instance_id=? and x.begin_ms between ? and ? order by x.begin_ms',(run,inst,a,b)).fetchall()
    st=[x for x in cc if x[0] in (245143,245146,245190,245148) or 'Beasttamer' in x[1] or 'Saberfang' in x[1]]
    g=[]
    for x in st:
        if g and (x[2]>max(y[3] or b for y in g)+2000 or x[2]>g[0][2]+45000): break
        g.append(x)
    s0=g[0][2] if g else None; s1=max(y[3] or b for y in g) if g else None
    # stairs to causeway as accept.py: from the stairs' first blow to the next pack's
    nxt=next((x for x in cc if s1 and x[2]>s1 and x[0] in(245146,245143,245139)),None)
    n=[x for x in cc if x[0]==NAL]; n0=n[0][2] if n else None; n1=max((x[3] or b) for x in n) if n else None
    dd=c.execute(f"select e.t,e.guid,e.payload from event_row e where e.run_id=? and e.feature='death' and e.type='died' and e.guid in ({G}) and e.t between ? and ? order by e.t",(run,a,b)).fetchall()
    ts=[t for t, in c.execute(f'select t from member_sample where run_id={run} and guid in ({G}) and t between {a} and {b} union select t from damage_done where run_id={run} and guid in ({G}) and t between {a} and {b} order by 1')]
    gp=max([y-x for x,y in zip(ts,ts[1:])] or [0]); gs=max([y-x for x,y in zip(ts,ts[1:]) if s0 and s0<=y<=s1+3000] or [0])
    first=c.execute('select target from damage_taken limit 0') if 0 else None
    fb=c.execute(f'select min(t) from damage_done where run_id={run} and guid in ({G}) and target in (select id from unit where entry={NAL}) and t between {a} and {b}').fetchone()[0]
    lb=c.execute(f'select max(t) from damage_done where run_id={run} and guid in ({G}) and target in (select id from unit where entry={NAL}) and t between {a} and {b}').fetchone()[0]
    r=dict(lab=lab,res=res,stairs=(s1-s0)/1000 if g else None,to_cause=(nxt[2]-s0)/1000 if nxt and s0 else None,nal=(lb-fb)/1000 if fb else None,deaths=len(dd),gap=gp,gs=gs)
    # plan orders
    O={}
    for t,p in c.execute("select t,payload from event_row where run_id=? and type='order' and instance_id=? and t between ? and ? order by t,id",(run,inst,a,b)):
        p=json.loads(p)
        if p.get('kind')=='burst': O.setdefault(p.get('window'),{})[p['order_id']]=(t,p)
    W=[(t,json.loads(p)) for t,p in c.execute("select t,payload from event_row where run_id=? and type='burst_window' and instance_id=? and t between ? and ? order by t",(run,inst,a,b))]
    nw=[(t,p) for t,p in W if p.get('anchor_id')==NAL and p.get('result')=='opened']
    miss=[]; tot=fired=0
    if nw:
        w0=nw[0][1]['window']
        for t,p in O.get(w0,{}).values():
            tot+=1; ok=p['state']=='fired'; fired+=ok
            if not ok: miss.append((p.get('spell_name') or p.get('action'),p['state'],p.get('reason'),round((t-fb)/1000,1)))
    r.update(steps=(fired,tot),miss=miss,opened=round((nw[0][0]-fb)/1000,1) if nw and fb else None)
    R.append(r)
    print(f"{lab} {res} stairs fight {r['stairs']} to next stand {r['to_cause']} | Nalorakk {r['nal']} s | deaths {[(round((t-a)/1000),round((t-s0)/1000) if s0 else None,mem[g],json.loads(p).get('killer_name'),json.loads(p).get('cause')) for t,g,p in dd]} | longest update {gp} ms, at the stairs {gs} | window opened {r['opened']} pressed {fired}/{tot} {miss}")
    if fb:
        sch=[(round((t-fb)/1000),json.loads(p)) for t,p in c.execute("select t,payload from event_row where run_id=? and type='burst_schedule' and instance_id=? and t between ? and ? order by t",(run,inst,fb-90000,fb+3000))]
        print('     schedule before him',[(t,p['result'],p['next_pull'],p.get('joins')) for t,p in sch])
print('median: stairs fight',med([r['stairs'] for r in R if r['stairs']]),'to next stand',med([r['to_cause'] for r in R if r['to_cause']]),'Nalorakk',med([r['nal'] for r in R if r['nal']]),'| steps',sum(r['steps'][0] for r in R),'/',sum(r['steps'][1] for r in R),'| parties without a death',sum(not r['deaths'] for r in R),'of',len(R))
