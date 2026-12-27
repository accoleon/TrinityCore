.separator ' '
create temp table rg as select distinct guid from keystone_member where spec=261;
create temp table c as select guid g,t,json_extract(payload,'$.spell') s,json_extract(payload,'$.power_before') e from event_row where guid in rg and feature='rotation' and type in ('cast_verified','cast_unverified') and json_extract(payload,'$.spell') in (53,185438,197835,196819,441776,319175,280719,426591,114014,5938,315496);
create temp table gp as select g,t t1,lead(t) over(partition by g order by t) t2,s s1,lead(s) over(partition by g order by t) s2,lead(e) over(partition by g order by t) e2 from c;
delete from gp where t2-t1<1200 or t2-t1>10000 or t2 is null;
create temp table gw as select gp.*,(t2-t1-1000)/1000.0 idle,(select count(*) from damage_done d where d.guid=gp.g and d.spell=0 and d.t between t1+300 and t2) wh,(select count(*) from member_aura a where 0) x from gp;
select 'total idle s per party', sum(idle)/14, count(*)/14 from gw;
select 'melee?',wh>0, case when e2>=95 then 'full' when e2>=62 then '62-95' else '<62' end b, round(sum(idle)/14,1), count(*)/14 from gw group by 2,3;
select 'next',s2,wh>0,round(sum(idle)/14,1),count(*)/14, round(avg(e2)) from gw group by 2,3 having sum(idle)/14>4 order by 4 desc;
select 'gates in gaps (>=1.5s idle)', json_extract(r.payload,'$.gate') gt, json_extract(r.payload,'$.spell') sp, count(*) n from gw join event_row r on r.guid=gw.g and r.t between t1 and t2 and r.feature='rotation' and r.type='cast' where idle>=0.5 group by 2,3 order by n desc limit 25;
