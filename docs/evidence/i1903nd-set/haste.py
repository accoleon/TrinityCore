import sqlite3,json
c=sqlite3.connect('file:/tmp/nd.sqlite?mode=ro&immutable=1',uri=True); nm=dict(c.execute('select guid,name from bot')); st={}
for t,p in c.execute("select t,payload from event where run_id=3 and feature='run' and type='keystone'"):
    d=json.loads(p)
    if d['result']=='running': st.setdefault(d['holder'][-2:],t-d['elapsed_ms'])
rows={}
for t,g,p in c.execute("select t,guid,payload from event where run_id=3 and feature='controller' and type='order' and json_extract(payload,'$.action')='haste' order by t"):
    d=json.loads(p); k=nm[g][-2:]; rows.setdefault((k,d['order_id']),[]).append((round((t-st[k])/1000),d['state'],d['reason'],d['window'],d['offset_ms']))
for (k,i),r in sorted(rows.items(),key=lambda x:(x[0][0],x[1][0][0])): print(k,'window',r[0][3],'offset',r[0][4],[(a,b,c) for a,b,c,_,_ in r])
print()
for k in ('aa','ac','ai','ak','am','an'):
    for t,g,p in c.execute("select t,guid,payload from event where run_id=3 and feature='pull' and type='chain' and json_extract(payload,'$.result') in ('begin','stand','end','timeout') order by t"):
        if nm.get(g,'')[-2:]!=k: continue
        s=(t-st[k])/1000; d=json.loads(p)
        if s>1000: print(k,round(s),d['result'],d['chain'],d.get('pack'),d.get('alive'),d.get('why') or d.get('reason') or '')
