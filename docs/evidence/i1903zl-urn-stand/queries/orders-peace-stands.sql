.separator ' | '
create temp table ev as select e.instance_id i, round((e.t-k.started_ms)/1000.0,1) s, substr(b.name,1,8) n, e.feature||'/'||e.type ty, e.payload p, e.x x, e.y y from event_row e join keystone_run k on k.instance_id=e.instance_id left join bot b on b.guid=e.guid where e.t-k.started_ms between 0 and 560000;
.print == 453 orders
select i,s,n,json_extract(p,'$.state'),json_extract(p,'$.reason') from ev where ty='controller/order' and json_extract(p,'$.kind')='gate' and json_extract(p,'$.spawn')=11000453 and json_extract(p,'$.state') not in('accepted') order by i,s;
.print == peace rows
select i,s,json_extract(p,'$.result'),json_extract(p,'$.left_ms'),json_extract(p,'$.known'),json_extract(p,'$.draw_ms'),json_extract(p,'$.held_ms') from ev where ty='pull/carry' and json_extract(p,'$.result') like 'peace%' order by i,s;
.print == stands
select i,s,json_extract(p,'$.result'),round(json_extract(p,'$.way_x')),round(json_extract(p,'$.way_y')),round(json_extract(p,'$.x')),round(json_extract(p,'$.y')),json_extract(p,'$.spends_open'),json_extract(p,'$.beside_spend'),json_extract(p,'$.blocker_entry') from ev where ty='pull/carry' and json_extract(p,'$.boss')=241812 and json_extract(p,'$.result') like 'stand%' order by i,s;
.print == deaths
select i,s,n,json_extract(p,'$.killer_name'),round(x),round(y) from ev where ty='death/died' order by i,s;
.print == dance/tech round stand2
create temp table st as select i, min(s) s from ev where ty='controller/burst_window' and json_extract(p,'$.window')=2 and json_extract(p,'$.result')='stood' group by 1;
select e.i, st.s, group_concat(cast(round(e.s-st.s) as int)||':'||case json_extract(p,'$.spell') when 185313 then 'D' when 280719 then 'T' when 121471 then 'B' else 'G' end,' ') from (select * from ev order by s) e join st on st.i=e.i where e.n='Flarnisa' and ty='rotation/cast_verified' and json_extract(p,'$.spell') in (185313,280719,121471,426591) and e.s-st.s between -45 and 45 group by 1;
