.separator ' | '
create temp table w as select guid from bot where name like 'Seichelnim%';
create temp table a as select guid,t,lead(t) over (partition by guid,spell order by t,id) t2,spell,what,stacks,duration_ms du from member_aura where spell in (1269394,334783,1300670,445584) and guid in (select guid from w);
select spell,what,stacks,count(*)/14.0,sum(t2-t)/14000.0 secs,avg(du) from a group by 1,2,3 order by 1,2,3;
.print stacks at Overpower/Cleave/MS hit
create index temp.ai on a(guid,spell,t);
select d.spell,(select case when what=2 then 0 else stacks end from a where a.guid=d.guid and a.spell=1269394 and a.t<=d.t order by a.t desc limit 1) st,count(*),round(avg(amount)) from damage_done d where d.spell in (7384,845) and d.guid in (select guid from w) and not flags&2 group by 1,2;
