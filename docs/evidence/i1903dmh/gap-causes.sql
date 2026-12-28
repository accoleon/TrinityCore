create temp table sp(guid integer primary key, s text);
insert into sp values (98,'Sub'),(109,'Sub'),(118,'Sub'),(129,'Sub'),(138,'Sub'),(149,'Sub'),(158,'Sub'),(104,'Feral'),(124,'Feral'),(144,'Feral'),(164,'Feral'),(105,'Outlaw'),(125,'Outlaw'),(145,'Outlaw'),(165,'Outlaw'),
(99,'Arms'),(103,'Arms'),(108,'Arms'),(114,'Arms'),(119,'Arms'),(123,'Arms'),(128,'Arms'),(134,'Arms'),(139,'Arms'),(143,'Arms'),(148,'Arms'),(154,'Arms'),(159,'Arms'),(163,'Arms');
create temp table c as select e.guid,e.t,cast(json_extract(payload,'$.spell') as int) s from event_row e join sp using(guid) where run_id=3 and feature='rotation' and type='cast_verified';
create index temp.ci on c(guid,t);
create temp table g as select guid,s0,t0,t,s sn from (select guid,t,s,lag(t) over w t0, lag(s) over w s0 from c window w as (partition by guid order by t)) where t-t0 between 1900 and 12000;
delete from g where not exists (select 1 from damage_done d where d.guid=g.guid and d.t between g.t0 and g.t and d.run_id=3);
create temp table a as select g.guid,s0,t0,t,sn,(select s from sp where sp.guid=g.guid) sp from g where s0 not in (446035);
create temp table u as select a.*,
 exists(select 1 from event_row e where e.guid=a.guid and e.t between t0+900 and a.t and e.type='cast' and payload like '%out_of_range%') oor,
 exists(select 1 from event_row e where e.guid=a.guid and e.t between t0+300 and a.t-300 and e.type='cast_unverified') unv,
 exists(select 1 from event_row e where e.guid=a.guid and e.t between t0+300 and a.t and e.type='cast' and payload like '%gather_draw%') gd,
 exists(select 1 from event_row e where e.guid=a.guid and e.t between t0+300 and a.t and e.type='cast' and payload like '%casting_disabled%') dis,
 exists(select 1 from event_row e where e.guid=a.guid and e.t between t0+300 and a.t and e.type='cast' and payload like '%not_cast%' and payload like '%threat%') thr,
 (select cast(json_extract(payload,'$.power_before') as int) from event_row e where e.guid=a.guid and e.t=a.t and e.type='cast_verified' limit 1) pw from a where sp in ('Arms','Feral');
.print spec, first matching cause, n, idle s, mean power at the next cast
select sp, case when unv then '1 a cast without a seen effect' when dis then '2 casting_disabled' when gd then '3 gather_draw' when oor then '4 out_of_range' when thr then '5 threat' when pw<350 and sp='Arms' or pw<45 and sp='Feral' then '6 no power' else '7 none of these' end k,count(*),sum(t-t0-1400)/1000,round(avg(pw)) from u group by 1,2;
.print cause 7: next spell
select sp,sn,count(*),sum(t-t0-1400)/1000 from u where not(unv or dis or gd or oor or thr) group by 1,2 having count(*)>9 order by 1,4 desc;
.print cause 7: phase - an override / moving etc 
select u.sp,e.type||'|'||coalesce(json_extract(payload,'$.what'),json_extract(payload,'$.kind'),'')||'|'||coalesce(json_extract(payload,'$.why'),json_extract(payload,'$.reason'),'') k,count(distinct t0||u.guid) n from u join event_row e on e.guid=u.guid and e.t between u.t0+1000 and u.t-200 where not(unv or dis or gd or oor or thr) and e.feature not in ('metrics','owner','timeline') and e.type not in ('order','defensive_forecast') group by 1,2 having n>22 order by 1,3 desc;
