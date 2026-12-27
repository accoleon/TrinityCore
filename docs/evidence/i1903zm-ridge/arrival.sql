.mode list
.separator |
create temp table z as select k.run_id r,k.instance_id i,(select min(begin_ms) from creature_combat c join unit u on u.id=c.unit where c.instance_id=k.instance_id and entry=250478) t from keystone_run k;
.print inst|Maulers in 8 yd (first second both)|creatures within 8 yd at 3,4,5,6,7,8 s
create temp table tk as select z.i,s.t,s.x/100.0 x,s.y/100.0 y from z join member_sample s on s.instance_id=z.i and s.t between z.t and z.t+10000 join bot b using(guid) where b.class=6;
create temp table cs as select z.i,round((s.t-z.t)/1000.0) s,u.entry en,u.low,(select sqrt((s.x/100.0-tk.x)*(s.x/100.0-tk.x)+(s.y/100.0-tk.y)*(s.y/100.0-tk.y)) from tk where tk.i=z.i order by abs(tk.t-s.t) limit 1) d from z join creature_sample s on s.instance_id=z.i and s.t between z.t and z.t+10000 join unit u on u.id=s.unit where u.entry in(241872,241874,241869,241911,241876,250478);
select i,(select min(s) from (select s,count(*) n from cs c where c.i=cs.i and en=241872 and d<=9 group by s) where n>=2),(select group_concat(n,' ') from (select s,sum(d<=9) n from cs c where c.i=cs.i and s between 3 and 9 group by s)) from cs group by i;
