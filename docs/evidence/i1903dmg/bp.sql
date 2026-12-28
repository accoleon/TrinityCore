.separator ' '
create temp table v as select guid,t/300 b,min(t) t,count(*) n,min(case when flags&2 then null else amount end) mn, max(case when flags&2 then null else amount end) mx from damage_done where guid in (98,118) and spell=319175 and t between 1798419229720 and 1798419324720 group by 1,2;
select guid,(t-1798419229720)/1000.0,'n='||n,mn,mx,
 (select json_extract(e.payload,'$.points_before') from event_row e where e.guid=v.guid and e.feature='rotation' and e.type='cast_verified' and json_extract(e.payload,'$.spell')=319175 and e.t between v.t-700 and v.t+700 limit 1) pts,
 (select group_concat(sp||':'||st,' ') from (select m.spell sp, (select case when what=2 then 0 else stacks end from member_aura x where x.guid=v.guid and x.spell=m.spell and x.t<=v.t-30 order by x.t desc limit 1) st from member_aura m where m.guid=v.guid and m.spell in (185422,121471,1269163,470398,470406,441326,1287771,1264297,462128,1307910,1317581,469703,1236994) group by 1) where st>0) a
from v order by guid,t;
