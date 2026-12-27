.separator ' | '
create temp table w as select guid from bot where name like 'Seichelnim%';
create temp table a as select * from member_aura where guid in (select guid from w) and spell=386633;
create index temp.ai on a(guid,t);
.print ep rows what stacks n
select what,stacks,count(*) from a group by 1,2;
create temp table d as select * from damage_done where guid in (select guid from w) and spell in (12294,50622,167105);
create index temp.di on d(guid,spell,t);
create temp table ms as select guid,t,min(id) id,count(*) n from d where spell=12294 group by 1,2;
create temp table m2 as select ms.*, exists(select 1 from d b where b.guid=ms.guid and b.spell=50622 and b.t between ms.t-100 and ms.t+100) bs,
 (select what from a where a.guid=ms.guid and a.t<ms.t-20 order by a.t desc,a.id desc limit 1) lastw,
 (select stacks from a where a.guid=ms.guid and a.t<ms.t-20 order by a.t desc,a.id desc limit 1) lasts,
 exists(select 1 from a where a.guid=ms.guid and a.what=2 and a.t between ms.t-20 and ms.t+200) rem from ms;
.print bs lastwhat laststacks removed n avgtargets
select bs,lastw,lasts,rem,count(*),round(avg(n),2) from m2 group by 1,2,3,4;
.print noncrit median by state, plain first target
select bs,lastw,lasts,count(*),avg(d.amount),min(d.amount) from m2 join damage_done d on d.id=m2.id where not (d.flags&2) group by 1,2,3;
.print strikes of 50622 number of targets
select n,count(*),round(avg(av)) from (select guid,t,count(*) n,avg(amount) av from damage_done where spell=50622 and guid in (select guid from w) and not flags&2 group by 1,2) group by 1;
