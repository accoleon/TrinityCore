create temp table h as select d.t,d.guid,count(*) n,sum(amount) dmg from damage_done d join w on w.guid=d.guid join k on k.i=d.instance_id where d.spell=845 and d.t between k.t0 and k.t0+480000 group by 1,2;
create temp table h2 as select h.*,(select stacks from member_aura a where a.guid=h.guid and a.spell=334783 and a.what<>2 and a.t between h.t-15000 and h.t-1 and not exists(select 1 from member_aura b where b.guid=a.guid and b.spell=334783 and b.what=2 and b.t between a.t and h.t-60) order by a.t desc,a.id desc limit 1) st from h;
.print cleave casts and HITS by stacks: casts, hits, hits a cast
select coalesce(st,0),count(*),sum(n),round(avg(n),1),round(1.0*sum(n)/(select sum(n) from h2),3) from h2 group by 1;
.print stackless with 3+ targets: what was the last single-target strike's number of creatures, previous 4.5 s: strikes with two targets
create temp table sl as select h2.*,(select group_concat(sp) from (select p.sp from cv p where p.guid=h2.guid and p.c0 between h2.t-9000 and h2.t-200 order by p.c0)) seq from h2 where st is null and n>=3;
select seq,count(*) from sl group by 1 order by 2 desc limit 40;
