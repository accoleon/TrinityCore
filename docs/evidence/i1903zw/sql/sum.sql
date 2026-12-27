.print == keys
select count(*) from k;
create temp table n as select count(*) n from k;
.print == stance: presses a key, seconds a key; fighting or not
select hits_before>0,round(count(*)/(select 1.0*n from n),1),round(sum(d)/(select n from n),1),round(avg(d),1) from iv2 group by 1;
.print == casts a key by 281000 Execute, 163201, 12294 own, 7384, 845, 1464, 1269383, 107574, 167105, 260708
select sp,round(count(*)/(select 1.0*n from n),1) from cv group by 1;
.print == bladestorms a key; avatar within 20 s; smash within 10 s
select round(count(*)/(select 1.0*n from n),1),round(avg(av is not null and c0-av<20000),2),round(avg(sm is not null and c0-sm<10000),2) from bs;
.print == bladestorms on 1-2 and 3+ creatures: n, under neither, under smash
select case when n<3 then '1-2' else '3+' end g,count(*),sum(coalesce(c0-sm,99999)>=10000 and coalesce(c0-av,99999)>=20000),round(avg(coalesce(c0-sm,99999)<10000),2) from bt group by 1;
.print == avatar with a smash within 3 s: all, on 1-2 creatures, on 3+
select round(avg(x),2),round(avg(case when tg<3 then x end),2),round(avg(case when tg>=3 then x end),2) from (select abs(min(coalesce(c0-sm,99999),coalesce(nsm-c0,99999)))<=3000 x,(select count(distinct target) from damage_done d where d.guid=av.guid and d.t between c0 and c0+3000) tg from av);
.print == smash with avatar up or following within 1.5 s
select round(avg(exists(select 1 from cv p where p.guid=c.guid and p.sp=107574 and p.c0 between c.c0-20000 and c.c0+1500)),2) from cv c where sp=167105;
.print == lowest health in member samples: least, median of keys
create temp table lo as select w.name,min(100.0*m.hp/m.max_hp) x from member_sample m join w on w.guid=m.guid join k on k.i=m.instance_id where m.t between k.t0 and k.t0+480000 group by 1;
select round(min(x),1),(select round(avg(x),1) from (select x from lo order by x limit 2-(select n from n)%2 offset ((select n from n)-1)/2)) from lo;
.print == deaths of the Warrior; of all; damage taken a key, percent of health
select (select count(*) from damage_taken x join w on w.guid=x.guid join k on k.i=x.instance_id where x.killed=1 and x.t<k.t0+480000),(select count(*) from damage_taken x join k on k.i=x.instance_id where x.killed=1 and x.t<k.t0+480000),(select round(sum(100.0*x.health_removed/x.max_hp)/(select n from n)) from damage_taken x join w on w.guid=x.guid join k on k.i=x.instance_id where x.t between k.t0 and k.t0+480000);
