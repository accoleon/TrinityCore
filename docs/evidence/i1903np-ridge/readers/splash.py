# Cryo Surge 1239871 hits on members a carry, by route: ours (DB RUN) and the logs. usage: splash.py DB RUN
import sys,sqlite3,pickle,collections as C
d=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=int(sys.argv[2])
for i,r,s in d.execute("select instance_id,route,started_ms from keystone_run where run_id=?",(run,)).fetchall():
    ap=d.execute("select count(*) from event_row where run_id=? and instance_id=? and feature='dispel' and type='applied' and payload like '%1239860%'",(run,i)).fetchone()[0]
    h=d.execute("select count(*),count(distinct guid),coalesce(sum(damage),0) from damage_taken where run_id=? and instance_id=? and spell=1239871",(run,i)).fetchone()
    en=[x[0] for x in d.execute("select json_extract(payload,'$.age_ms') from event_row where run_id=? and instance_id=? and feature='dispel' and type='ended' and payload like '%1239860%'",(run,i))]
    print(r,i,'carries',ap,'splash hits',h[0],'damage M',round(h[2]/1e6,1),'median carry s',round(sorted(en)[len(en)//2]/1000,1) if en else None)
refs=pickle.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903nm-spirit/work/refs.pkl','rb'))
print({k:(type(v).__name__,len(v) if hasattr(v,'__len__') else v) for k,v in refs[0].items()})
