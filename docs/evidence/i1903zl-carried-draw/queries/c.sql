.separator ' | '
create temp table ev as select e.instance_id i, (e.t-k.started_ms)/100/10.0 s, b.name n, e.feature f, e.type ty, e.payload p from event_row e join keystone_run k on k.instance_id=e.instance_id left join bot b on b.guid=e.guid where e.feature in ('gate','pull') and (e.t-k.started_ms) between 90000 and 330000;
.print == per key: last pool use begin, its end, pack gather, 453 errand/landed
select i, max(case when ty='use' and json_extract(p,'$.use_entry') in (245638,245698) then s end) lastfish, max(case when ty='use_end' and json_extract(p,'$.use_entry') in (245638,245698) and json_extract(p,'$.result')='landed' then s end) fishend, min(case when ty='carry' and json_extract(p,'$.result')='gather' then s end) gather, min(case when ty='errand' and json_extract(p,'$.spawn')=11000453 then s end) e453, max(case when ty='use_end' and json_extract(p,'$.spawn')=11000453 then s end) l453, max(case when ty='use_end' and json_extract(p,'$.use_entry')=245821 then s end) lastspend, min(case when ty='carry' and json_extract(p,'$.result')='floor_ready' then s end) floor, max(case when ty='done' then s end) done from ev group by i;
.print == fish durations
select i,s,n,json_extract(p,'$.result'),json_extract(p,'$.ms') from ev where ty='use_end' and json_extract(p,'$.use_entry') in (245638,245698) order by i,s;
.print == broken etc
select i,s,n,ty,substr(p,60,200) from ev where ty in ('broken_off','turned_back','none') and s>150;
