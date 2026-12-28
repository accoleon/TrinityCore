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
create temp table o as select * from u where oor and not unv and not dis and not gd;
.print oor: reason of the target change in the gap (digits cut), n, s
select sp, coalesce((select substr(rtrim(replace(json_extract(payload,'$.reason'),'the ',''),'0123456789'),1,50) from event_row e where e.guid=o.guid and e.t between t0-300 and o.t and e.type='assist' and payload like '%"attack"%' order by e.t limit 1),'no change') r,count(*),sum(t-t0-1400)/1000 from o group by 1,2 order by 1,4 desc;
.print no change: caller of the walk in it
select sp, coalesce((select json_extract(payload,'$.caller') from event_row e where e.guid=o.guid and e.t between t0-600 and o.t and e.type='leg' order by e.t limit 1),(select 'move:'||json_extract(payload,'$.why') from event_row e where e.guid=o.guid and e.t between t0-600 and o.t and e.type='move_ability' order by e.t limit 1),(select 'hazard:'||json_extract(payload,'$.what') from event_row e where e.guid=o.guid and e.t between t0-600 and o.t and e.type='hazard' order by e.t limit 1),'none') k,count(*),sum(t-t0-1400)/1000 from o where not exists(select 1 from event_row e where e.guid=o.guid and e.t between t0-300 and o.t and e.type='assist' and payload like '%"attack"%') group by 1,2 order by 1,4 desc;
.print gather_draw gaps of Arms by key: which key second (median by party)
select count(distinct guid), round(avg(t-t0)) from u where gd and sp='Arms';
