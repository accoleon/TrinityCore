# live.py DB [T0] : per party the keystone clock, the carry rows, wipes and deaths, The Hoardmonger
import sqlite3,sys,json,time
c=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True,timeout=60); T0=int(sys.argv[2]) if len(sys.argv)>2 else 0
names=dict(c.execute("select guid,name from bot")); now=int(time.time()*1000)
for run,t0,g,p in c.execute("select run_id,t,guid,payload from event where feature='run' and type='keystone' and t>? order by t",(T0,)).fetchall():
    d=json.loads(p)
    if d.get('result')!='running' or not names.get(g): continue
    s=names[g][-2:]; q=",".join(str(k) for k,n in names.items() if n and n[-2:]==s)
    r=[]
    for t,ty,f,p in c.execute(f"select t,type,feature,payload from event where run_id=? and guid in ({q}) and t>=? and (feature='pull' and type in('carry','leftover') or feature='wipe' or feature='death' and type='died') order by t",(run,t0)):
        d2=json.loads(p); a=round((t-t0)/1000)
        if f=='death': r.append(f"{a}:died")
        elif f=='wipe':
            if d2.get('result')=='detected': r.append(f"{a}:WIPE")
        elif ty=='carry': r.append(f"{a}:{d2['result']}")
        elif d2.get('boss') or d2.get('result') in('overlap','joined'): r.append(f"{a}:L-{d2.get('result')}{'B' if d2.get('boss') else ''}")
    e=[(round((o-t0)/1000),round(((x or now)-t0)/1000),y) for o,x,y in c.execute("select opened_ms,ended_ms,result from encounter where run_id=? and instance_id=? and name='The Hoardmonger' order by opened_ms",(run,d.get('instance_id')))]
    print(s,'+%s'%d.get('level'),'now',round((now-t0)/1000),' '.join(r),'BOSS',e)
