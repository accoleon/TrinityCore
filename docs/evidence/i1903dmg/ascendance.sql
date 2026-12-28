-- every Ascendance 114050: planned step or rotation row, encounter or not, creatures struck in the 8 s after it
create temp table a as select guid,t from event_row where guid in (100,120,140,160) and feature='rotation' and type='cast_verified' and json_extract(payload,'$.spell')=114050;
create temp table b as select a.*, (select count(distinct d.target) from damage_done d where d.guid=a.guid and d.t between a.t and a.t+8000) n,
 exists(select 1 from event_row e where e.guid=a.guid and e.feature='controller' and e.type='order' and e.t between a.t-1500 and a.t+1500 and json_extract(e.payload,'$.kind')='burst' and json_extract(e.payload,'$.state')='fired' and json_extract(e.payload,'$.spell')=114050) planned from a;
select planned, case when n<=2 then '1-2' when n<=4 then '3-4' else '5+' end creatures, count(*) presses from b group by 1,2;
select planned, guid, t, n from b where n<=2;
