.separator ' | '
create temp table ev as select e.instance_id i, round((e.t-k.started_ms)/1000.0,1) s, substr(b.name,1,8) n, e.feature||'/'||e.type ty, e.payload p, e.x x, e.y y from event_row e join keystone_run k on k.instance_id=e.instance_id left join bot b on b.guid=e.guid where e.t-k.started_ms between 0 and 560000;
.print == patrol holds after 170 s
select i,s,json_extract(p,'$.result'),json_extract(p,'$.wait_s'),json_extract(p,'$.waited_ms'),json_extract(p,'$.spawn_id'),json_extract(p,'$.walk') from ev where ty='pull/patrol_pass' and s between 170 and 300 order by i,s;
.print == chain skips on carried pack
select i,s,json_extract(p,'$.result'),json_extract(p,'$.why'),json_extract(p,'$.spawn_id') from ev where ty='pull/chain' and json_extract(p,'$.chain')=2147725460 and json_extract(p,'$.result') in ('skip','dropped','joined') and s<340 order by i,s;
.print == broken pool uses
select i,s,n,json_extract(p,'$.spawn'),json_extract(p,'$.result'),json_extract(p,'$.ms') from ev where ty='gate/use_end' and json_extract(p,'$.use_entry') in (245638,245698) and json_extract(p,'$.result')<>'landed' and s>175 order by i,s;
.print == second-gather kill time from stand, deaths by boss
select i,round(max(s)) from ev where ty='pull/kill' and s<240 group by i;
