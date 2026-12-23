import sqlite3,pickle,json
D='/home/accoleon/.claude-personal/jobs/25936b7b/tmp/'
P=pickle.load(open('pulls.pkl','rb')); out={}
for p in P:
    f=p['id'][:2]; e=p['enc']; e=dict(e) if not isinstance(e,dict) else e
    if p is P[0]: print({k:v for k,v in e.items() if k in('id','opened_ms','instance_id','started_ms','map')})
    c=sqlite3.connect(f'file:{D}{f}.sqlite?mode=ro&immutable=1',uri=True)
    t0=e['opened_ms']; holy=[g for g,n in p['mem'].items() if 'Holy' in str(n) or 'Brae' in str(n)]
    u=[]
    for g in holy or list(p['mem']):
        for t,y,pl in c.execute("select t,type,payload from event where run_id=2 and guid=? and feature='trinket' and t between ? and ?",(g,t0-400000,t0+330000)):
            d=json.loads(pl)
            if d.get('spell')==1291894 and y=='used': u.append(round((t-t0)/1000,1))
    out[p['id']]=u; print(p['id'],p['mem'] if not holy else '',u)
pickle.dump(out,open('ves.pkl','wb'))
