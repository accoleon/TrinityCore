import sys,sqlite3,os
sys.path.insert(0,'/home/accoleon/wowmidnight/tools/lib')
from pathlib import Path; import zstcache
RT=Path('/home/accoleon/wowmidnight-runtime')
src,out=sys.argv[1],sys.argv[2]
p=Path(src); p=zstcache.materialize(p,RT) if zstcache.is_zst(p) else p
if os.path.exists(out): os.remove(out)
w=sqlite3.connect(out,uri=True)
w.execute("attach 'file:%s?mode=ro&immutable=1' as s"%p)
w.executescript("""
create table b as select * from s.bot where name like 'Tuflash%' or name like 'Viadok%';
create table e as select e.id,e.run_id,e.t,e.guid,feature,type,payload,b.name from s.event e join b using(guid) where subsystem='Combat' and feature in ('rotation','damage','cooldown','spacing','metrics') and map=2825 or type='used';
create index eg on e(name,run_id,t); create index et on e(type);
create table lead as select run_id,t,payload from s.event where subsystem='Group' and feature='pull' and type in ('stand_pack','chain','begin','stand');
""")
print(w.execute("select type,count(*) from e group by 1").fetchall())
print(w.execute("select run_id,build from s.run").fetchall())
