.separator ' '
.print set22, Black Powder 319175 and Secret Technique 282449 (7 points): potion up / down, crit share, mean plain
create temp table p as select guid,t from member_aura where guid in (98,118,138,158) and spell=1236994 and what=0;
select d.spell, exists(select 1 from p where p.guid=d.guid and d.t between p.t and p.t+30000) potion, count(*), sum((flags&2)>0)*100/count(*) crit, cast(avg(case when flags&2 then null else amount end) as int) plain from damage_done d where d.guid in (98,118,138,158) and d.spell in (319175,282449) group by 1,2;
