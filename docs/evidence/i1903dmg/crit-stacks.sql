-- critical hits of Black Powder 319175, Secret Technique 282449, Shuriken Storm 197835 by the stacks of Devastating Power 1310414 at the hit
create temp table m as select guid,t,case when what=2 then stacks-0 else stacks end st, what from member_aura where guid in (98,118,138,158) and spell=1310414;
create index temp.mi on m(guid,t);
select d.spell, (select st from m where m.guid=d.guid and m.t<=d.t order by m.t desc limit 1)/4*4 k, count(*), sum((d.flags&2)>0)*100/count(*) from damage_done d where d.guid in (98,118,138,158) and d.spell in (319175,282449,197835) group by 1,2;
