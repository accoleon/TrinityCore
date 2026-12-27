.separator ' | '
create temp table c as select e.instance_id i,(e.t-k.started_ms)/1000.0 s,json_extract(payload,'$.result') r,json_extract(payload,'$.why') w,json_extract(payload,'$.chain') ch,payload p,e.t t,k.started_ms s0 from event_row e join keystone_run k on k.instance_id=e.instance_id where e.feature='pull' and e.type='chain';
create temp table g as select i,s0,ch,s b,t bt,json_extract(p,'$.pack') pack,json_extract(p,'$.living') living,(select min(t) from c x where x.i=c.i and x.t>c.t and json_extract(x.p,'$.pull_n') is not null and json_extract(x.p,'$.trail') is not null) et from c where r='begin';
.print == snow field gathers: begin, end, how, drawn, left, tank lowest pct from damage rows
select g.i,round(b) b,living,round((et-s0)/1000.0) e,(select r from c where c.i=g.i and c.t=et and json_extract(p,'$.trail') is not null) how,(select json_extract(p,'$.alive')||'/'||json_extract(p,'$.dropped') from c where c.i=g.i and c.t=et and json_extract(p,'$.trail') is not null) alive_left,(select min(hp*100/max_hp) from damage_taken d where d.guid=91+5*g.i and d.max_hp>0 and d.t between bt and et) low,(select min(hp*100/max_hp) from member_sample d where d.guid=91+5*g.i and d.max_hp>0 and d.t between bt and et) low_sample from g where ch=16220 order by 1,2;
.print == first begin to the last of the creatures of chain dead
with f as (select i,s0,min(bt) bt from g where ch=16220 group by i) select f.i, round((min(bt)-s0)/1000.0) b, count(*) fought, sum(cc.end_by='death' or cc.killer is not null) dead, round((max(cc.end_ms)-bt)/1000.0) secs from f join creature_combat cc on cc.instance_id=f.i join unit u on u.id=cc.unit where cc.begin_ms>=bt-2000 and u.entry in (241874,241872,241869,241876,241911,241808,241809) and cc.begin_x between 4200 and 4560 and cc.begin_y between -5700 and -5440 group by f.i;
.print == stops, waits
select i,round(s),r,w,ch,json_extract(p,'$.leg')||'/'||json_extract(p,'$.legs') leg,round(json_extract(p,'$.tank_hp_pct')) hp,json_extract(p,'$.wait_ms') ms from c where (r in ('stop','health_wait','health_wait_end')) order by i,s;
.print == broken gathers of all chains
select i,ch,round(s),r,json_extract(p,'$.alive') alive,json_extract(p,'$.dropped') lft,json_extract(p,'$.resumes') res from c where json_extract(p,'$.trail') is not null and json_extract(p,'$.dropped')>0 order by i,s;
.print == deaths
select k.instance_id i,(t-k.started_ms)/1000 s,b.name,substr(payload,1,160) from event_row e join keystone_run k on k.instance_id=e.instance_id join bot b on b.guid=e.guid where e.feature='death' and e.type in ('died','death') order by 1,2;
.print == distinct end_by
select end_by,reason,count(*) from creature_combat group by 1,2;
