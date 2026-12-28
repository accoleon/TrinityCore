.separator ' '
create temp table p as select guid,t from member_aura where guid in (98,118,138,158) and spell=1236994 and what=0;
create temp table a as select guid,spell,t,what from member_aura where guid in (98,118,138,158) and spell in (185422,121471); create index temp.ai on a(guid,spell,t);
create temp table h as select d.guid,d.t,d.amount, exists(select 1 from p where p.guid=d.guid and d.t between p.t and p.t+30000) pot, exists(select 1 from p where p.guid=d.guid and d.t between p.t+30000 and p.t+90000) aft,
 coalesce((select what!=2 from a where a.guid=d.guid and a.spell=185422 and a.t<=d.t order by a.t desc limit 1),0) dance, coalesce((select what!=2 from a where a.guid=d.guid and a.spell=121471 and a.t<=d.t order by a.t desc limit 1),0) blades
from damage_done d where d.guid in (98,118,138,158) and d.spell=319175 and not d.flags&2;
select 'ours', case when pot then 'in' else 'after' end w, 'dance='||dance,'blades='||blades,count(*),cast(avg(amount) as int) from h where pot or aft group by 2,3,4;
