.mode column
.headers on
create temp table c as select distinct e.guid,e.t,cast(json_extract(e.payload,'$.spell') as int) s from event_row e join bot b on b.guid=e.guid where b.name like 'Seichelnim%' and e.type in('cast_verified','cast_unverified') and cast(json_extract(e.payload,'$.spell') as int) in (107574,446035,227847,167105);
create temp table a as select guid,t,(t-(select max(t) from c x where x.guid=c.guid and x.s in(446035,227847) and x.t<=c.t))/1000.0 before_s,((select min(t) from c x where x.guid=c.guid and x.s in(446035,227847) and x.t>c.t)-t)/1000.0 after_s,((select min(abs(x.t-c.t)) from c x where x.guid=c.guid and x.s=167105))/1000.0 cs from c where s=107574;
select case when min(ifnull(before_s,999),ifnull(after_s,999))<=3 then '1 within 3 s' when before_s<=12 then '2 Bladestorm 3-12 s earlier' when after_s<=12 then '3 Bladestorm 3-12 s later' when before_s<=30 then '4 12-30 s earlier' else '5 further' end k,count(*) n,round(avg(before_s),1) b,round(avg(after_s),1) a from a group by 1;
select case when cs<=3 then 'smash within 3 s' else 'smash further' end k,count(*) from a group by 1;
