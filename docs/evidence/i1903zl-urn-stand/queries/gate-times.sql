.separator ' | '
create temp table ev as select e.instance_id i, (e.t-k.started_ms)/1000.0 s, substr(b.name,1,8) n, e.type ty, e.payload p,e.feature f from event_row e join keystone_run k on k.instance_id=e.instance_id left join bot b on b.guid=e.guid where e.feature in ('gate','pull','death','controller') and e.type not in ('order') and e.t-k.started_ms between 0 and 560000;
create temp table cb as select c.instance_id i,(c.begin_ms-k.started_ms)/1000.0 b,(c.end_ms-k.started_ms)/1000.0 e,c.end_by eb,u.entry en,c.begin_x x,c.begin_y y from creature_combat c join unit u on u.id=c.unit join keystone_run k on k.instance_id=c.instance_id;
create temp table t as select k.instance_id i,
(select min(s) from ev where i=k.instance_id and ty='chain' and json_extract(p,'$.chain')=16100 and json_extract(p,'$.result')='draw') d2,
(select min(s) from ev where i=k.instance_id and ty='carry' and json_extract(p,'$.result')='gather' and json_extract(p,'$.boss')=241812) draw,
(select min(b) from cb where i=k.instance_id and en in (241808,241813,241814) and x between 4240 and 4330 and y between -5195 and -5135 and b>180) blow,
(select max(s) from ev where i=k.instance_id and ty='use_end' and json_extract(p,'$.use_entry') in (245638,245698) and json_extract(p,'$.result')='landed') pool,
(select max(s) from ev where i=k.instance_id and ty='use_end' and json_extract(p,'$.spawn')=11000453 and json_extract(p,'$.result')='landed') a453,
(select max(s) from ev where i=k.instance_id and ty='use_end' and json_extract(p,'$.use_entry')<>245821 and json_extract(p,'$.result')='landed') lastg,
(select max(s) from ev where i=k.instance_id and ty='use_end' and json_extract(p,'$.use_entry')=245821 and json_extract(p,'$.result')='landed') urn,
(select min(s) from ev where i=k.instance_id and ty='carry' and json_extract(p,'$.result')='floor_ready') gate,
(select min(b) from cb where i=k.instance_id and en=241812) boss,
(select max(e) from cb where i=k.instance_id and en=241812 and eb='killed') dead,
(select count(*) from ev where i=k.instance_id and f='death' and ty='died') deaths
from keystone_run k;
alter table t add column k2 real; 
update t set k2=(select max(s) from ev where i=t.i and ty='kill' and s<coalesce(t.blow,999));
.print i | d2 | k2(last kill before carried blow) | draw | blow | pool | 453 | lastgather | urn | gate | boss | dead | deaths
select i,round(d2),round(k2),round(draw,1),round(blow,1),round(pool,1),round(a453,1),round(lastg,1),round(urn,1),round(gate,1),round(boss,1),round(dead),deaths from t;
.print medians: k2, draw, blow, blow-pool, 453, 453-draw, urn, urn-lastgather, gate, boss, boss-k2, dead(n)
select 'k2', (select round(avg(v),1) from (select v from (select k2 v from t where k2 is not null) order by v limit 2-(select count(k2) from t)%2 offset (select (count(k2)-1)/2 from t))), (select count(k2) from t);
select 'draw', (select round(avg(v),1) from (select v from (select draw v from t where draw is not null) order by v limit 2-(select count(draw) from t)%2 offset (select (count(draw)-1)/2 from t))), (select count(draw) from t);
select 'blow', (select round(avg(v),1) from (select v from (select blow v from t where blow is not null) order by v limit 2-(select count(blow) from t)%2 offset (select (count(blow)-1)/2 from t))), (select count(blow) from t);
select 'blow-pool', (select round(avg(v),1) from (select v from (select blow-pool v from t where blow-pool is not null) order by v limit 2-(select count(blow-pool) from t)%2 offset (select (count(blow-pool)-1)/2 from t))), (select count(blow-pool) from t);
select 'a453', (select round(avg(v),1) from (select v from (select a453 v from t where a453 is not null) order by v limit 2-(select count(a453) from t)%2 offset (select (count(a453)-1)/2 from t))), (select count(a453) from t);
select 'a453-draw', (select round(avg(v),1) from (select v from (select a453-draw v from t where a453-draw is not null) order by v limit 2-(select count(a453-draw) from t)%2 offset (select (count(a453-draw)-1)/2 from t))), (select count(a453-draw) from t);
select 'a453-blow', (select round(avg(v),1) from (select v from (select a453-blow v from t where a453-blow is not null) order by v limit 2-(select count(a453-blow) from t)%2 offset (select (count(a453-blow)-1)/2 from t))), (select count(a453-blow) from t);
select 'urn', (select round(avg(v),1) from (select v from (select urn v from t where urn is not null) order by v limit 2-(select count(urn) from t)%2 offset (select (count(urn)-1)/2 from t))), (select count(urn) from t);
select 'urn-lastg', (select round(avg(v),1) from (select v from (select urn-lastg v from t where urn-lastg is not null) order by v limit 2-(select count(urn-lastg) from t)%2 offset (select (count(urn-lastg)-1)/2 from t))), (select count(urn-lastg) from t);
select 'gate', (select round(avg(v),1) from (select v from (select gate v from t where gate is not null) order by v limit 2-(select count(gate) from t)%2 offset (select (count(gate)-1)/2 from t))), (select count(gate) from t);
select 'boss', (select round(avg(v),1) from (select v from (select boss v from t where boss is not null) order by v limit 2-(select count(boss) from t)%2 offset (select (count(boss)-1)/2 from t))), (select count(boss) from t);
select 'boss-k2', (select round(avg(v),1) from (select v from (select boss-k2 v from t where boss-k2 is not null) order by v limit 2-(select count(boss-k2) from t)%2 offset (select (count(boss-k2)-1)/2 from t))), (select count(boss-k2) from t);
select 'boss-draw', (select round(avg(v),1) from (select v from (select boss-draw v from t where boss-draw is not null) order by v limit 2-(select count(boss-draw) from t)%2 offset (select (count(boss-draw)-1)/2 from t))), (select count(boss-draw) from t);
select 'dead', (select round(avg(v),1) from (select v from (select dead v from t where dead is not null) order by v limit 2-(select count(dead) from t)%2 offset (select (count(dead)-1)/2 from t))), (select count(dead) from t);
select 'deaths',sum(deaths) from t;
