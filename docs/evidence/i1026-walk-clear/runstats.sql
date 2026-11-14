with s0 as (
  select t t0, json_extract(payload,'$.group') g, json_extract(payload,'$.instance_id') inst
  from event where subsystem='Group' and feature='run' and type='enter' and json_extract(payload,'$.what')='start'),
s as (select s0.*, coalesce((select min(t) from event e where e.subsystem='Group' and e.feature='run' and e.type='end' and json_extract(e.payload,'$.group')=s0.g and json_extract(e.payload,'$.instance_id')=s0.inst and e.t>s0.t0), 9e18) t1 from s0),
ev as (select e.*, json_extract(e.payload,'$.group') g, json_extract(e.payload,'$.instance_id') inst from event e where e.subsystem='Group' and e.feature in ('pull','wipe','run')),
w as (select s.*, (select min(t) from ev where ev.feature='wipe' and ev.type='wipe' and json_extract(ev.payload,'$.result')='detected' and ev.g=s.g and ev.inst=s.inst and ev.t between s.t0 and s.t1) tw from s)
select g, inst, t0,
  round((tw-t0)/1000.0,1) s_to_first_wipe,
  (select count(*) from ev where ev.feature='pull' and ev.type='pull' and json_extract(ev.payload,'$.result')='pulling' and ev.g=w.g and ev.inst=w.inst and ev.t>=w.t0 and ev.t<coalesce(w.tw,w.t1)) pulls_before_first_wipe,
  (select count(*) from ev where ev.feature='pull' and ev.type='pull' and json_extract(ev.payload,'$.result')='pulling' and ev.g=w.g and ev.inst=w.inst and ev.t between w.t0 and w.t1) pulls_total,
  (select sum(json_extract(payload,'$.in_pack')=1)||'/'||count(*) from ev where ev.feature='pull' and ev.type='kill' and ev.g=w.g and ev.inst=w.inst and ev.t between w.t0 and w.t0+120000) in_pack_kills_first120s,
  (select count(*) from ev where ev.feature='wipe' and ev.type='wipe' and json_extract(ev.payload,'$.result')='detected' and ev.g=w.g and ev.inst=w.inst and ev.t between w.t0 and w.t1) wipes_detected,
  (select json_extract(payload,'$.ended_by')||' wipes='||json_extract(payload,'$.wipes')||' seconds='||json_extract(payload,'$.seconds')||' done='||json_extract(payload,'$.done')||'/'||json_extract(payload,'$.total') from ev where ev.feature='run' and ev.type='end' and ev.g=w.g and ev.inst=w.inst and ev.t=w.t1) run_end,
  (select group_concat(distinct json_extract(payload,'$.result')) from ev where ev.feature='run' and ev.type='leave' and ev.guid is null and ev.g=w.g and ev.inst=w.inst and ev.t between w.t0 and w.t1+1000) group_leave
from w order by t0;
