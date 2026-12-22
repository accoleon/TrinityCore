import sqlite3,json,collections
D='/home/accoleon/wowmidnight-runtime/evidence/i1903ea/party-run-1.sqlite'
c=sqlite3.connect(f"file:{D}?mode=ro",uri=True); R=50
names=dict(c.execute("select guid,name from bot")); K={}
for t,g,p in c.execute("select t,guid,payload from event where run_id=? and feature='run' and type='keystone' order by t",(R,)):
    d=json.loads(p)
    if d["result"]=="running": K.setdefault(names[g][-2:],(t,d["instance_id"]))
def mem(s): return [g for g,n in names.items() if n[-2:]==s and n[:4] in("Viad","Kuko","Tufl","Tret","Saed")]
HK={}
for s,(t0,inst) in K.items():
    r=c.execute("select ended_ms from encounter where run_id=? and instance_id=? and name like '%Hoardmonger%' and result='kill'",(R,inst)).fetchone()
    if r: HK[s]=r[0]
SP={s:(c.execute("select min(opened_ms) from encounter where run_id=? and instance_id=? and name like '%Sentinel%'",(R,K[s][1])).fetchone()[0]) for s in K}
