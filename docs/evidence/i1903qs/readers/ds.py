import sqlite3,pickle
con=sqlite3.connect('file:/home/accoleon/.claude-personal/jobs/25936b7b/tmp/qf.sqlite?mode=ro&immutable=1',uri=True)
for x in pickle.load(open('qf.pkl','rb')):
    if x['enc']!=3207 or x['inst']>4: continue
    for g,(sp,role) in x['pl'].items():
        if sp not in (65,262): continue
        for r in con.execute("select t,feature,type,substr(payload,1,260) from event where run_id=2 and guid=? and t between ? and ? and (payload like '%Divine Shield%' or payload like '%:642,%' or payload like '%:642}%' or type='death')",(g,x['a']-3000,x['a']+22000)):
            print(x['inst'],sp,round((r[0]-x['a'])/1000,1),*r[1:])
