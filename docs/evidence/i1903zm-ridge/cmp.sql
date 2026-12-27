.mode list
.separator |
create temp table z0 as select k.run_id r,k.instance_id i,(select min(begin_ms) from creature_combat c join unit u on u.id=c.unit where c.run_id=k.run_id and c.instance_id=k.instance_id and entry=250478) t,(select max(t) from event_row e where e.instance_id=k.instance_id) last from keystone_run k;
.print recorded after the Squall's first hit, s
select group_concat(i||':'||(last-t)/1000,' ') from z0;
create temp table z as select * from z0 where last-t>110000 and i not in (select 12 where (select count(*) from z0 where i=5 and last-t>300000));
create temp table n as select count(*) n from z; select 'keys',n from n;
create temp table d as select z.i,b.class cl,u.entry,(d.t-z.t)/1e3 s,amount+ifnull(absorbed,0) a,ifnull(absorbed,0) ab from z join damage_done d on d.instance_id=z.i and d.run_id=z.r and d.t between z.t-20000 and z.t+110000 join bot b using(guid) left join unit u on u.id=d.target;
.print M per key by class: draw 0-10 10-25 25-65 65-100
select cl,round(sum(a*(s<0))/n/1e6,2),round(sum(a*(s>=0 and s<10))/n/1e6,2),round(sum(a*(s>=10 and s<25))/n/1e6,2),round(sum(a*(s>=25 and s<65))/n/1e6,2),round(sum(a*(s>=65 and s<100))/n/1e6,2) from d,n group by 1 union all select 'all',round(sum(a*(s<0))/n/1e6,2),round(sum(a*(s>=0 and s<10))/n/1e6,2),round(sum(a*(s>=10 and s<25))/n/1e6,2),round(sum(a*(s>=25 and s<65))/n/1e6,2),round(sum(a*(s>=65 and s<100))/n/1e6,2) from d,n;
.print M per key by target: 0-25 25-65 65-100, absorbed
select entry,round(sum(a*(s>=0 and s<25))/n/1e6,2),round(sum(a*(s>=25 and s<65))/n/1e6,2),round(sum(a*(s>=65 and s<100))/n/1e6,2),round(sum(ab)/n/1e6,2) from d,n group by 1 having sum(a)/n>1e6;
.print tombs: count, median-ish mean life
select count(*)*1.0/n,round(avg((end_ms-begin_ms)/1e3),2) from z join creature_combat c on c.instance_id=z.i join unit u on u.id=c.unit,n where entry=246591 and begin_ms between z.t and z.t+100000;
.print damage taken 0-100 M a key, top spells
select d.spell,round(sum(damage+d.absorbed)/n/1e6,1) from z join damage_taken d on d.instance_id=z.i and d.t between z.t and z.t+100000,n group by 1 order by 2 desc limit 7;
