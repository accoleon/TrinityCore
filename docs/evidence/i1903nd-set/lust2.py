import sqlite3,json,collections
c=sqlite3.connect('file:/tmp/nd.sqlite?mode=ro&immutable=1',uri=True); nm=dict(c.execute('select guid,name from bot')); st={}
for t,p in c.execute("select t,payload from event where run_id=3 and feature='run' and type='keystone'"):
    d=json.loads(p)
    if d['result']=='running': st.setdefault(d['holder'][-2:],t-d['elapsed_ms'])
rows=c.execute("select t,guid,type,payload from event where run_id=3 and (type in ('keystone_lust','lust_order') or (type='order' and json_extract(payload,'$.kind')='lust')) order by t").fetchall()
for t,g,ty,p in rows:
    k=nm.get(g,'')[-2:]; d=json.loads(p)
    if k not in st: continue
    s=(t-st[k])/1000
    if k in('ac','ai','am','an') : print(k,round(s,1),nm[g],ty,{x:d[x] for x in d if x in('state','reason','spell','held','result','wait','why','from_pull_ms','target_entry','late_ms','victim_entry','from_stand_ms')})
for n,k,a,b in (('Vouteiglelac','ac',1220,1231),('Flarideisai','ai',1678,1700),('Vouteiglelam','am',1140,1158),('Flarideisan','an',36,46)):
    g=next(x for x,m in nm.items() if m==n); lo,hi=st[k]+a*1000,st[k]+b*1000
    print('==',n); 
    for t,f,ty,p in c.execute("select t,feature,type,payload from event where run_id=3 and guid=? and t between ? and ? and type in ('cast','cast_verified','cast_refused','died','threat_stop','stop_order') order by t",(g,lo,hi)):
        d=json.loads(p); print('  ',round((t-st[k])/1000,1),ty,d.get('spell'),d.get('spell_name',''),d.get('result',''),d.get('killer_name',''))
    print('  auras',[(round((t-st[k])/1000,1),s,w) for t,s,w in c.execute("select t,spell,what from member_aura where run_id=3 and guid=? and t between ? and ? and spell in (1241463,1241464,1241467,57724,80354,57723,264689,390435,1239871)",(g,lo-60000,hi))])
