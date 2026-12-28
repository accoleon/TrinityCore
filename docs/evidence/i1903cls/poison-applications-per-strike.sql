.mode list
create temp view w as select m.guid,c.begin_ms b,c.end_ms e from keystone_member m join creature_combat c on c.instance_id=m.keystone_run join unit u on u.id=c.unit and u.entry in (241812,244100,246404) where m.spec=259 and c.end_ms is not null;
create temp table s as select d.id,d.guid,d.t,d.spell,d.target,d.amount from damage_done d join w on w.guid=d.guid and d.t between w.b and w.e where d.kind in (0,1);
create index temp.ss on s(guid,target,t);
create temp table e as select a.guid,a.t t0,(select min(z.t) from member_aura z where z.guid=a.guid and z.spell=32645 and z.what=2 and z.t>=a.t) t1 from member_aura a where a.spell=32645 and a.what=0;
create temp table h as select s.*, exists(select 1 from e where e.guid=s.guid and s.t between e.t0+30 and e.t1-30) env,
 (select count(*) from s p where p.guid=s.guid and p.target=s.target and p.spell=383414 and p.t between s.t and s.t+2) amp,
 (select count(*) from s p where p.guid=s.guid and p.target=s.target and p.spell=113780 and p.t between s.t and s.t+2) dead,
 (select count(*) from s p where p.guid=s.guid and p.target=s.target and p.spell in (0,51723,5374,27576,1265795,1265794,185565,32645) and p.t between s.t-2 and s.t+2) strikes
 from s where s.spell in (0,51723);
select spell,env,strikes,count(*),round(avg(amp),2),round(avg(dead),2),round(avg(amp>0),2),round(avg(dead>0),2) from h group by 1,2,3 having count(*)>30;
select 'amp hist, single strike, no envenom',spell,amp,count(*) from h where strikes=1 and env=0 group by 2,3;
select 'envenom up share', sum(t1-t0)/1000 from e;
select 'E2';
create temp table dm as select a.guid,a.t t0 from event_row a where a.type='cast_verified' and a.payload like '%"spell":360194%';
select 'hist env',spell,(exists(select 1 from dm where dm.guid=h.guid and h.t between dm.t0-500 and dm.t0+16500)) deathmark,amp,dead,count(*) from h where strikes=1 and env=1 group by 2,3,4,5 having count(*)>5;
