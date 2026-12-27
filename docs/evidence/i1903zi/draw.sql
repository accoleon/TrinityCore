.separator ' | '
create temp table g as select e.instance_id i,k.started_ms s0,min(e.t) b from event_row e join keystone_run k using(instance_id) where feature='pull' and type='chain' and json_extract(payload,'$.chain')=16220 and json_extract(payload,'$.result')='begin' group by 1;
create temp table f as select g.*,(select min(t) from event_row x where x.instance_id=g.i and x.feature='pull' and x.type='chain' and x.t>g.b and json_extract(x.payload,'$.trail') is not null) et from g;
create temp table l as select i,b,s0,et,(select max(end_ms) from creature_combat cc join unit u on u.id=cc.unit where instance_id=i and begin_ms>=b-2000 and u.entry in (241874,241872,241869,241876,241911,241808,241809) and begin_x between 4200 and 4560 and begin_y between -5700 and -5440 and end_by='killed') e from f;
select group_concat(i||':'||round((e-b)/1000.0),' ') from l;
.print lowest health in the draw (samples), begin to end
select group_concat(i||':'||(select min(hp*100/max_hp) from member_sample d where d.guid=91+5*i and max_hp>0 and d.t between b and et),' '), round(avg((et-b)/1000.0)) from f;
.print Icebound Fortitude in the draw: second, forecast 8 s, real 8 s
select f.i, round((a.t-s0)/1000.0) s, (select round(json_extract(payload,'$.ahead_pct')) from event_row e where e.guid=a.guid and e.type='defensive_worth' and json_extract(payload,'$.spell')=48792 and e.t between a.t-3000 and a.t order by t desc limit 1) fc, (select round(sum(health_removed+absorbed)*100.0/max(max_hp)) from damage_taken d where d.guid=a.guid and d.t between a.t and a.t+8000 and max_hp>0) real from f join member_aura a on a.guid=91+5*i and a.spell=48792 and a.what=0 and a.t between b-3000 and et;
