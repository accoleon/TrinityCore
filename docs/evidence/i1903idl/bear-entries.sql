create table if not exists bs as select guid,t,t2,(t2-t)/1000.0 d from (select guid,t,what,lead(t) over (partition by guid order by t) t2 from member_aura where run_id=3 and guid in (104,124,144,164) and spell=5487 and what in (0,2)) where what=0;
.print the bear cast rows
select json_extract(payload,'$.rule') r, json_extract(payload,'$.source') s,count(*) from event_row where run_id=3 and guid in (104,124,144,164) and type like 'cast%' and json_extract(payload,'$.spell')=5487 group by 1,2,type limit 20;
select type,substr(payload,1,500) from event_row where run_id=3 and guid in (104) and type like 'cast%' and json_extract(payload,'$.spell')=5487 limit 4;
.print long stays
select guid,t,round(d,1) from bs where d>=3 order by d desc;
.print consecutive aura what sequence for 5487
select what,count(*) from member_aura where run_id=3 and guid in (104,124,144,164) and spell=5487 group by 1;
.print stays with no 5487 cast_verified within 700 ms of the start: what was cast at the start
create temp table n as select *,exists(select 1 from event_row e where e.guid=bs.guid and e.t between bs.t-400 and bs.t+900 and type='cast_verified' and json_extract(payload,'$.spell')=5487) v from bs;
select v,count(*),round(sum(d)),(d<1.0) short from n group by 1,4;
select json_extract(payload,'$.spell') s,type,count(*) from n join event_row e on e.guid=n.guid and e.t between n.t-300 and n.t+700 where not v and type in ('cast_verified','cast_unverified','cast') group by 1,2 order by 3 desc limit 8;
.print sample aura rows 104
select t-1798439573318,what,stacks,duration_ms from member_aura where run_id=3 and guid=104 and spell in (5487) and what<>1 limit 12;
.print trash casts at 80+: damaging spells within 2.5 s
select spell,source,(select name from unit where id=source),count(*),round(avg(100.0*health_removed/max_hp)) from damage_taken d join (select e.guid,e.t from event_row e where run_id=3 and guid in (104,124,144,164) and type='cast_verified' and json_extract(payload,'$.spell')=5487) c on c.guid=d.guid and d.t between c.t-100 and c.t+2500 where 100.0*health_removed/max_hp>=8 group by 1,3 order by 4 desc limit 22;
.print what else
select type,substr(payload,1,400) from event_row where guid=104 and type in ('defensive_forecast','defensive_plan','guard_plan') limit 3;
drop table n;
create temp table n as select *,exists(select 1 from event_row e where e.guid=bs.guid and e.t between bs.t-400 and bs.t+900 and type='cast_verified' and json_extract(payload,'$.spell')=5487) v from bs;
.print unverified: event types near
select type,substr(coalesce(json_extract(payload,'$.what'),json_extract(payload,'$.kind'),json_extract(payload,'$.spell'),''),1,40) k,count(distinct n.t||n.guid) c from n join event_row e on e.guid=n.guid and e.t between n.t-250 and n.t+60 where not v and e.feature not in ('metrics','owner','timeline') group by 1,2 order by 3 desc limit 25;
.print auras applied by itself within 60 ms
select spell,count(distinct n.t||n.guid) c from n join member_aura a on a.guid=n.guid and a.what=0 and a.t between n.t-60 and n.t+60 where not v group by 1 order by 2 desc limit 12;
.print any event with 5487, by type
select type,feature,count(*),min(substr(payload,1,300)) from event_row where run_id=3 and guid in (104,124,144,164) and payload like '%5487%' group by 1,2 order by 3 desc limit 10;
.print combat of all stays
select v,exists(select 1 from damage_done x where x.guid=n.guid and x.t between n.t-4000 and n.t+4000) c,count(*),round(sum(d)) from n group by 1,2;
