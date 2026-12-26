import sqlite3,json,collections as C
d=sqlite3.connect('file:ol.sqlite?mode=ro',uri=True); run=d.execute('select max(run_id) from keystone_run').fetchone()[0]
for ki,inst,st in d.execute("select id,instance_id,started_ms from keystone_run where run_id=? and route='log-24460440' order by 2",(run,)).fetchall():
    M={s:g for g,s in d.execute('select guid,spec from keystone_member where keystone_run=?',(ki,))}; g=M[268]; h=M[65]
    forb=d.execute("select t,guid,spell,what from member_aura where run_id=? and guid in(?,?) and spell=25771 and t between ? and ?",(run,g,h,st,st+130000)).fetchall()
    print('KEY',inst,'forbearance',[(round((t-st)/1000,1),'pal' if x==h else 'tank',w) for t,x,s,w in forb])
    dead=(d.execute('select min(t) from damage_taken where run_id=? and guid=? and killed=1 and t>?',(run,g,st)).fetchone()[0] or st+130000)
    # brews
    T=d.execute('select t,health_removed+coalesce(absorbed,0),max_hp from damage_taken where run_id=? and guid=? and spell=124255 and t>=? order by t',(run,g,st)).fetchall()
    B=[t for t,p in d.execute("select t,payload from event_row where run_id=? and guid=? and type in('cast_verified','cast_unverified') and payload like '%:119582,%' and t between ? and ? order by t",(run,g,st+30000,dead))]
    S=d.execute('select t,100.0*hp/max_hp from member_sample where run_id=? and guid=? order by t',(run,g)).fetchall()
    def pool(t):
        k=[x for x in T if t-1200<=x[0]<=t-150]; return round(100*20*k[-1][1]/k[-1][2]) if k else 0
    print('  brews sec:pool%:hp',' '.join(f'{(t-st)/1000:.0f}:{pool(t)}:{[x[1] for x in S if x[0]<=t-100][-1]:.0f}' for t in B))
    nc=C.Counter()
    for x,n in((g,'tank'),(h,'pal')):
        for t,p in d.execute("select t,payload from event_row where run_id=? and guid=? and type='cast' and payload like '%not_cast%' and t between ? and ?",(run,x,st+40000,dead)):
            j=json.loads(p)
            if j.get('spell') in(633,6940,115203,1241059,119582,'633','6940') or j.get('gate') in('guard_plan','interference'): nc[n,j.get('spell'),j.get('gate')]+=1; print('    ',n,round((t-st)/1000,1),j.get('spell'),j.get('gate'),j.get('target'))
