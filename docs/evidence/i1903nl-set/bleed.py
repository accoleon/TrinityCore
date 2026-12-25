"""Damage to the members other than the tank by the two spells that kill them (Razor Talons' bleed 1238439, the Spirit's hunger 1238725), M health in seconds 0-200 and the most targets bleeding at once; ours beside the log. uv run --with click python bleed.py <archive> <run>"""
import sys,sqlite3,collections
A=sys.argv[1:]; src=open('/tmp/nh/logs.py').read().split('def log(r)')[0]; exec(src)
c=sqlite3.connect('file:%s?mode=ro'%A[0],uri=True); run=int(A[1]); W=(1238439,1238725,1297699)
for r in ('24953478','23351536','24460440','23320902','27677950'):
    x=ref(r); t=set(x.by_role('tank')); pl=[p for k in ('tank','healer','dps') for p in x.by_role(k)]; tot=collections.Counter(); tk=collections.Counter()
    for e in x.events('DamageTaken','Friendlies',0,200,check=False):
        if e.get('targetID') in pl and e.get('targetID') not in t and e['abilityGameID'] in W: tot[e['abilityGameID']]+=e.get('amount',0)+e.get('absorbed',0); tk[e['abilityGameID']]+=1
    print(r,'log ',' '.join(f"{w}: {tot[w]/1e6:5.1f} M in {tk[w]:3d}" for w in W))
    for i,s,k in c.execute('select instance_id,started_ms,id from keystone_run where run_id=? and route=? order by instance_id',(run,'log-'+r)).fetchall():
        T=c.execute("select guid from keystone_member where keystone_run=? and role='tank'",(k,)).fetchone()[0]
        d={a:(b or 0,n) for a,b,n in c.execute('select spell,sum(health_removed+absorbed),count(*) from damage_taken where run_id=? and instance_id=? and guid<>? and spell in (1238439,1238725,1297699) and t between ? and ? group by 1',(run,i,T,s,s+200000))}
        print('   ours',f'{i:2d}',' '.join(f"{w}: {d.get(w,(0,0))[0]/1e6:5.1f} M in {d.get(w,(0,0))[1]:3d}" for w in W))
