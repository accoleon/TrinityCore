#!/usr/bin/env python3
"""Each party of a wave from its staging on: deaths with their killer and open orders, recoveries, shelter holds, entries, boss pulls.
usage: wave.py DB RUN SUFFIXES [details]"""
import sqlite3,json,sys,collections
c=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); R=int(sys.argv[2]); det=len(sys.argv)>4
names=dict(c.execute("select guid,name from bot"))
now=c.execute("select max(t) from event where run_id=?",(R,)).fetchone()[0]
for s in sys.argv[3].split(','):
    m=[g for g,n in names.items() if n.endswith(s) and n[:4] in("Viad","Kuko","Tufl","Tret","Saed")]; q=",".join(map(str,m))
    st=c.execute(f"select t,type from event where run_id=? and guid in({q}) and feature='stage' and type in('atboss','afterboss') order by t desc limit 1",(R,)).fetchone()
    if not st: print(s,'not staged'); continue
    o=st[0]; ev=lambda w:c.execute(f"select t,guid,feature,type,payload,x,y from event where run_id=? and guid in({q}) and t>=? and {w} order by t",(R,o))
    pos=c.execute(f"select x,y from event where run_id=? and guid=? and x is not null order by t desc limit 1",(R,m[0])).fetchone()
    print(f"== {s} {st[1]} {(now-o)/1000:.0f} s since; {names[m[0]][:4]} at {pos}")
    D=[(t,g,x,y) for t,g,f,ty,p,x,y in ev("feature='death' and type='died'")]
    for t,g,x,y in D:
        last=c.execute("select payload from event where run_id=? and guid=? and t between ? and ? and feature='damage' and type='taken' order by t desc limit 1",(R,g,t-4000,t+50)).fetchone()
        d=json.loads(last[0]) if last else {}
        print(f"   died {(t-o)/1000:6.1f} {names[g][:4]} ({x:.0f},{y:.0f})",{k:d[k] for k in d if k in('source','attacker','spell','spell_name','amount','name')})
    for t,g,f,ty,p,x,y in ev("((feature='recovery' and type in('start','point','resume','bound','wipe_hold_end')) or (feature='shelter' and type='entry') or (feature='wipe'))") :
        d=json.loads(p); print(f"   {(t-o)/1000:6.1f} {names[g][:4]} {f}.{ty}",{k:(round(v,1) if isinstance(v,float) else v) for k,v in d.items() if k in('why','seconds','bound','wipe','result','path_yd','dead','ms_until_wind','x','y')})
    H=collections.Counter((json.loads(p)['sheltered'],json.loads(p).get('why','')) for t,g,f,ty,p,x,y in ev("feature='shelter' and type='hold'")); print('   holds',dict(H))
    for r in c.execute("select id,name,opened_ms,ended_ms,result from encounter where run_id=? and opened_ms>=? and instance_id=(select json_extract(payload,'$.instance_id') from event where run_id=? and guid=? and feature='run' and type='keystone' order by t desc limit 1)",(R,o,R,m[0])): print('   encounter',r[0],r[1],(r[2]-o)/1000,((r[3] or now)-r[2])/1000,r[4])
