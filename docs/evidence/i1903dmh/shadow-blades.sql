select payload from event_row where run_id=3 and feature='rotation' and type='cast_verified' and payload like '%:426591,%' limit 3;
create temp table c as select e.guid,e.t,cast(json_extract(payload,'$.spell') as int) s, json_extract(payload,'$.line') ln from event_row e where run_id=3 and feature='rotation' and type='cast_verified';
create index temp.ci on c(guid,s,t);
.print SB presses: s since the last Goremaw (press up to 3 s after counts as 0)
select case when exists(select 1 from c d where d.guid=c.guid and d.s=426591 and d.t between c.t-3000 and c.t+3000) then 'with' else 'since '||((c.t-(select max(t) from c d where d.guid=c.guid and d.s=426591 and d.t<c.t))/10000*10) end k,count(*) from c where s=121471 group by 1;
.print Goremaw by line and with ST within 3 s, (from no-Blades)
select ln, count(*), sum(exists(select 1 from c d where d.guid=c.guid and d.s=280719 and d.t between c.t-3000 and c.t+3000)) from c where s=426591 group by 1;
