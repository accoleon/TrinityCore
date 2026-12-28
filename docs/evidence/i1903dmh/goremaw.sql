.timer off
create temp table c as select e.guid,e.t,cast(json_extract(payload,'$.spell') as int) s from event_row e where run_id=3 and feature='rotation' and type='cast_verified';
create index temp.ci on c(guid,s,t);
.print distinct bots that cast Goremaw
select count(distinct guid) from c where s=426591;
create temp table g as select c.guid,c.t,(select min(t) from c d where d.guid=c.guid and d.s=280719 and d.t>=c.t-3000) st,(select max(t) from c d where d.guid=c.guid and d.s=280719 and d.t<c.t) pst,(select max(t) from c d where d.guid=c.guid and d.s=121471 and d.t<=c.t+1500) sb,(select max(t) from c d where d.guid=c.guid and d.s=185313 and d.t<=c.t+3000) sd from c where s=426591;
.print in Shadow Blades | bucket s to Secret Technique | n | mean s since previous ST | share with dance within 3 s
select (t-sb)<16000 inSB, case when (st-t)/1000<=3 then '0-3' when (st-t)/1000<=6 then '3-6' when (st-t)/1000<=10 then '6-10' when (st-t)/1000<=14 then '10-14' else '14+' end b, count(*), round(avg((t-pst)/1000.0),1), round(avg(sd>t-3000),2) from g group by 1,2;
.print
.print outside SB and later than 3 s: the casts from Goremaw to ST
select (st-t)/1000 d, count(*), seq from (select g.*, (select group_concat(s,' ') from (select s from c where c.guid=g.guid and c.t>g.t and c.t<=min(coalesce(g.st,g.t+12000),g.t+12000) order by c.t)) seq from g where (t-coalesce(sb,0))>=16000 and coalesce(st,t+99000)-t>3000) group by 1,3 order by 1 limit 70;
