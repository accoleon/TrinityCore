# Ranged arc stands (`encounter stand` kind ranged) re-logged 3+ times with the bot not moving (no_go_yd unchanged) and
# its spot over 2 yd away: the bot stands still for that long without reaching its arc slot.
# usage: python3 -I stand_stalls.py <bots-events.sqlite> <encounter id>
import sqlite3,json,sys,collections
db=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); enc=int(sys.argv[2])
t0,t1=db.execute('select opened_ms,ended_ms from encounter where id=?',(enc,)).fetchone()
rows=collections.defaultdict(list)
for g,t,p in db.execute("select guid,t,payload from event where feature='encounter' and type='stand' and t between ? and ? order by t",(t0,t1)):
    p=json.loads(p)
    if p['kind']=='ranged': rows[g].append((t,p))
for g,rs in rows.items():
    name=db.execute('select name from bot where guid=?',(g,)).fetchone()[0]
    runs=[];cur=[]
    for t,p in rs:
        if cur and abs(p['no_go_yd']-cur[-1][1]['no_go_yd'])<0.3 and p['spot_yd']>2 and t-cur[-1][0]<=6000: cur.append((t,p))
        else:
            if len(cur)>=3: runs.append(cur)
            cur=[(t,p)] if p['spot_yd']>2 else []
    if len(cur)>=3: runs.append(cur)
    for r in runs:
        print(name, round((r[0][0]-t0)/1000,1), round((r[-1][0]-r[0][0])/1000,1),'s', r[0][1]['target'], 'spot_yd', round(r[0][1]['spot_yd'],1), 'no_go_yd', round(r[0][1]['no_go_yd'],1),'spot_no_go',round(r[0][1]['spot_no_go_yd'],1),'rank',r[0][1]['rank'])
