.separator ' | '
create temp table ev as select e.instance_id i, (e.t-k.started_ms)/100/10.0 s, substr(b.name,1,9) n, e.type ty, e.payload p from event_row e join keystone_run k on k.instance_id=e.instance_id left join bot b on b.guid=e.guid where e.feature in ('gate','way') and e.t-k.started_ms between 180000 and 330000;
.print == last gathering use to last spend
select i,round(max(case when json_extract(p,'$.use_entry')<>245821 then s end),1) g,round(max(case when json_extract(p,'$.use_entry')=245821 then s end),1) sp from ev where ty='use_end' and json_extract(p,'$.result')='landed' group by 1;
.print == after the last gathering
select i,s,n,ty,json_extract(p,'$.result') r,json_extract(p,'$.spawn') sp,round(json_extract(p,'$.yd')) yd,round(json_extract(p,'$.puller_yd')) py,json_extract(p,'$.gathers_left') gl,json_extract(p,'$.spends_left') sl,json_extract(p,'$.ways') w,json_extract(p,'$.spawn_id') by_spawn from ev where (i=1 and s between 228 and 275 or i=7 and s between 236 and 275 or i=8 and s between 262 and 297) and ty not in ('pick') order by i,s;
