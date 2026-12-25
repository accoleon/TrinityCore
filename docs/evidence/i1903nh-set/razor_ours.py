import sqlite3,collections
for f,run in (('/tmp/nh/ne.sqlite',2),):
    c=sqlite3.connect('file:%s?mode=ro'%f,uri=True); U={i:e for i,e in c.execute('select id,entry from unit')}; R=collections.defaultdict(lambda:[collections.Counter(),collections.Counter(),collections.Counter()])
    for kid,inst,st,rt in c.execute('select id,instance_id,started_ms,route from keystone_run where run_id=?',(run,)).fetchall():
        tk=[g for g, in c.execute("select guid from keystone_member where keystone_run=? and role='tank'",(kid,))][0]; o,h,s=R[rt]
        for u,b,e in c.execute('select unit,begin_ms,end_ms from creature_combat where run_id=? and instance_id=? and begin_ms<?',(run,inst,st+260000)): s[U[u]]+=(min(e or 1e18,st+260000)-b)/1000
        for sp,v,n in c.execute('select spell,sum(health_removed),count(*) from damage_taken where run_id=? and instance_id=? and t<? and guid<>? group by spell',(run,inst,st+260000,tk)): o[sp]+=v or 0; h[sp]+=n
    for rt,(o,h,s) in R.items(): print(rt,{n:f"{o[a]/max(1,s[c_])/1e3:.1f}k, {h[a]/max(1,s[c_]):.2f} hits" for n,a,c_ in (('Razor Dive',1238439,241816),('Feast',1238725,245855),('Rotten',1297699,241813))},{k:round(s[k]) for k in (241816,245855,241813)})
