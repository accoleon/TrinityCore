.separator ' | '
create temp table ev as select e.instance_id i, round((e.t-k.started_ms)/1000.0,1) s, substr(b.name,1,8) n, e.feature||'/'||e.type ty, e.payload p, e.x x, e.y y from event_row e join keystone_run k on k.instance_id=e.instance_id left join bot b on b.guid=e.guid where e.t-k.started_ms between 0 and 560000;
.print == ai second gather and pool orders
select s,n,json_extract(p,'$.spawn'),json_extract(p,'$.state'),json_extract(p,'$.reason') from ev where i=9 and ty='controller/order' and json_extract(p,'$.kind')='gate' and json_extract(p,'$.step')='use' and s between 230 and 290 and json_extract(p,'$.state') not in('accepted') order by s;
.print == stand 2 -> last kill per key
select a.i,round(min(a.s)) stand,(select round(max(s)) from ev where i=a.i and ty='pull/kill' and s<min(a.s)+100) k from ev a where ty='controller/burst_window' and json_extract(p,'$.window')=2 and json_extract(p,'$.result')='stood' group by a.i;
.print == who ended the uses 'cast_result' at apples in combat
select i,s,n,json_extract(p,'$.spawn'),json_extract(p,'$.reason') from ev where ty='gate/use' and json_extract(p,'$.result')='gave_up' order by i,s;
