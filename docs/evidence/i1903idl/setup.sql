create table if not exists sp(guid integer primary key, s text, tank int, inst int, st int, en int, k int);
insert or ignore into sp select m.guid, case m.spec when 71 then 'Arms' when 103 then 'Feral' else m.spec end,(select guid from keystone_member t where t.keystone_run=k.id and t.role='tank'),k.instance_id,k.started_ms,coalesce(k.ended_ms,k.started_ms+2400000),k.id from keystone_member m join keystone_run k on k.id=m.keystone_run where m.spec in (71,103) and k.run_id=3;
create table if not exists c as select e.guid,e.t,cast(json_extract(payload,'$.spell') as int) s from event_row e join sp using(guid) where run_id=3 and feature='rotation' and type='cast_verified';
create index if not exists ci on c(guid,t);
create table if not exists g as select guid,s0,t0,t,s sn from (select guid,t,s,lag(t) over w t0, lag(s) over w s0 from c window w as (partition by guid order by t)) where t-t0 between 1900 and 12000;
create table if not exists u as select g.*,sp.s sp,sp.st,sp.tank,sp.inst,sp.k,
 exists(select 1 from event_row e where e.guid=g.guid and e.t between t0+900 and g.t and e.type='cast' and payload like '%out_of_range%') oor,
 exists(select 1 from event_row e where e.guid=g.guid and e.t between t0+300 and g.t-300 and e.type='cast_unverified') unv,
 exists(select 1 from event_row e where e.guid=g.guid and e.t between t0+300 and g.t and e.type='cast' and payload like '%gather_draw%') gd,
 exists(select 1 from event_row e where e.guid=g.guid and e.t between t0+300 and g.t and e.type='cast' and payload like '%casting_disabled%') dis,
 exists(select 1 from event_row e where e.guid=g.guid and e.t between t0+300 and g.t and e.type='cast' and payload like '%not_cast%' and payload like '%threat%') thr,
 (select cast(json_extract(payload,'$.power_before') as int) from event_row e where e.guid=g.guid and e.t=g.t and e.type='cast_verified' limit 1) pw from g join sp using(guid) where s0<>446035 and exists (select 1 from damage_done d where d.guid=g.guid and d.t between g.t0 and g.t and d.run_id=3);
