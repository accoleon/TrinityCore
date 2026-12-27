.mode column
.headers on
create temp table g as select e.id,e.guid,json_extract(e.payload,'$.from_t') f,json_extract(e.payload,'$.to_t') t,json_extract(e.payload,'$.gap_ms') ms from event_row e join bot b on b.guid=e.guid where b.name like 'Seichelnim%' and e.type='idle_gap';
create temp table r as select e.guid,e.t,json_extract(e.payload,'$.gate') gate from event_row e join bot b on b.guid=e.guid where b.name like 'Seichelnim%' and e.feature='rotation' and e.type='cast' and json_extract(e.payload,'$.what')='not_cast';
select count(*) gaps,sum(ms)/1000 sec,max(ms) longest from g;
select case when ms<1500 then '1-1.5' when ms<3000 then '1.5-3' else '3+' end len,count(*),sum(ms)/1000 sec from g group by 1;
select coalesce((select r.gate from r where r.guid=g.guid and r.t between g.f-300 and g.t group by gate order by count(*) desc,gate limit 1),'no refusal') cause,count(*) n,sum(ms)/1000 sec from g group by 1 order by 3 desc;
