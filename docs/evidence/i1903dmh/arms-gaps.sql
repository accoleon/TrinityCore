create temp table sp(guid integer primary key, s text);
insert into sp values (98,'Sub'),(109,'Sub'),(118,'Sub'),(129,'Sub'),(138,'Sub'),(149,'Sub'),(158,'Sub'),(104,'Feral'),(124,'Feral'),(144,'Feral'),(164,'Feral'),(105,'Outlaw'),(125,'Outlaw'),(145,'Outlaw'),(165,'Outlaw'),
(99,'Arms'),(103,'Arms'),(108,'Arms'),(114,'Arms'),(119,'Arms'),(123,'Arms'),(128,'Arms'),(134,'Arms'),(139,'Arms'),(143,'Arms'),(148,'Arms'),(154,'Arms'),(159,'Arms'),(163,'Arms');
create temp table c as select e.guid,e.t,cast(json_extract(payload,'$.spell') as int) s from event_row e join sp using(guid) where run_id=3 and feature='rotation' and type='cast_verified';
create index temp.ci on c(guid,t);
create temp table g as select guid,s0,t0,t,s sn from (select guid,t,s,lag(t) over w t0, lag(s) over w s0 from c window w as (partition by guid order by t)) where t-t0 between 1900 and 12000;
delete from g where not exists (select 1 from damage_done d where d.guid=g.guid and d.t between g.t0 and g.t and d.run_id=3);
.print Arms: length of gap after Bladestorm
select (t-t0)/500*0.5 b,count(*) from g join sp using(guid) where sp.s='Arms' and s0=446035 group by 1;
create temp table h as select g.*, exists(select 1 from event_row e where e.guid=g.guid and e.t between g.t0+900 and g.t and e.type='cast' and payload like '%out_of_range%') oor, exists(select 1 from event_row e where e.guid=g.guid and e.t between g.t0+900 and g.t and e.type='cast' and payload like '%gather_draw%') gd, exists(select 1 from event_row e where e.guid=g.guid and e.t between g.t0+300 and g.t and e.type='order' and payload like '%"target"%') ord from g join sp using(guid) where sp.s='Arms' and s0<>446035;
.print oor,gather,target order: n, s
select oor,gd,ord,count(*),sum(t-t0-1400)/1000 from h group by 1,2,3;
.print examples
select guid,t0,t-t0,s0,sn from h where oor and not gd order by (guid*7919+t0)%1000 limit 14;
