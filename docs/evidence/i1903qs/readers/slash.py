import sqlite3,json,pickle
con=sqlite3.connect('file:/home/accoleon/.claude-personal/jobs/25936b7b/tmp/qf.sqlite?mode=ro&immutable=1',uri=True)
P=pickle.load(open('qf.pkl','rb'))
for x in P:
    if x['enc']!=3209: continue
    first={}
    for t,g,ty,d in x['taken']:
        if d['spell']==1255577 and t-first.get(g,0)>12000: 
            first[g]=t; print('inst',x['inst'],'slash dot',round((t-x['a'])/1000,1),g,x['pl'][g])
            for r in con.execute("select t,subsystem,feature,type,x,y,substr(payload,1,330) from event where run_id=2 and guid=? and t between ? and ? and not (feature in ('damage','heal','metrics','aura','resource')) order by t",(g,t-7000,t+500)): print('   ',round((r[0]-x['a'])/1000,2),*r[1:4],r[4] and round(r[4],1),r[5] and round(r[5],1),r[6])
