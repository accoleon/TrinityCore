import sqlite3,sys,json,collections
DB="/home/accoleon/wowmidnight-runtime/stacks/active/i1903gh/logs/worldserver/bots-events.sqlite"
c=sqlite3.connect(f"file:{DB}?mode=ro",uri=True); nm=dict(c.execute("select guid,name from bot"))
run=c.execute("select max(run_id) from event").fetchone()[0]; who=sys.argv[1]
P={}
for t,g,p in c.execute("select t,guid,payload from event where run_id=? and feature='pull' and type='prepull' order by t",(run,)):
    if json.loads(p)['result']=='pull': P.setdefault(nm[g][-2:],t)
why=collections.Counter(); tot=0; lost=0; ph=collections.Counter()
for g,n in nm.items():
    s=n[-2:]
    if not n.startswith(who) or s not in P: continue
    ev=c.execute("select t,feature,type,payload from event where run_id=? and guid=? and t between ? and ? order by t",(run,g,P[s],P[s]+230000)).fetchall()
    end=next((t for t,f,ty,p in ev if f=='death' and ty=='died'),P[s]+200000); tot+=(end-P[s])/1000
    last=P[s]; buf=collections.Counter()
    for t,f,ty,p in ev:
        if t>end: break
        if f=='rotation' and ty=='cast_verified':
            if t-last>2300:
                lost+=(t-last-1300)/1000
                k=buf.most_common(1)[0][0] if buf else 'nothing'; why[k]+=(t-last-1300)/1000; ph[int(((t-P[s])/1000-9)%40.1//5*5)]+=(t-last-1300)/1000
            last=t; buf=collections.Counter()
        elif f=='rotation' and ty=='cast':
            j=json.loads(p)
            if j.get('what')=='not_cast': buf[(j['gate'],j['spell'],j.get('line'))]+=1
print(who,'seconds',round(tot),'lost',round(lost),'per min',round(lost/tot*60,1)); 
for k,v in why.most_common(10): print('  ',k,round(v))
print('  by seconds after a bellow',sorted((k,round(v)) for k,v in ph.items()))
