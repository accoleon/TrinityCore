-- Dodges of Rotten Ground 1297701 (avoid.hazard what=ground) of the melee members in a bots-events archive opened read-only:
-- the place against the melee reach (5.5 yd between the centres) of the creatures that fight (a place in reach: 4.25 yd, as the place lane counts it), the pools known then (each seen by the dodge
-- it caused, 21 s), and the nearest dry place in reach (rings of 1 to 14 yd round the member, 24 bearings, 1.6 yd off every pool).
-- free: the straight walk to it leaves every stretch of pool, overlapping ones as one, in under 5.9 yd (1 s at 7 yd/s less the 150 ms lag).
pragma temp_store=memory;
create temp table d as select e.id,e.t,e.instance_id i,e.guid,m.spec,e.x mx,e.y my,json_extract(payload,'$.spot_x') sx,json_extract(payload,'$.spot_y') sy,
 json_extract(payload,'$.path_yd') py,json_extract(payload,'$.chosen') ch,json_extract(payload,'$.hazard_x') hx,json_extract(payload,'$.hazard_y') hy,
 json_extract(payload,'$.source') src
 from event_row e join (select distinct guid,spec from keystone_member) m on m.guid=e.guid
 where subsystem='Combat' and feature='avoid' and type='hazard' and json_extract(payload,'$.what')='ground' and json_extract(payload,'$.spell')='Rotten Ground';
create temp table pool as select i,hx x,hy y,min(t) t0 from d group by i,round(hx,1),round(hy,1),(select 0);
create index temp.pi on pool(i,t0);
delete from d where spec not in (65,71,103,259,260,261,577);
create temp table f as select d.id,c.unit,c.x/100.0 x,c.y/100.0 y,max(c.t) t from d join creature_sample c on c.instance_id=d.i and c.t between d.t-1500 and d.t+100
 where c.hp>0 and c.target is not null group by d.id,c.unit;
create index temp.fi on f(id);
create temp table e as select d.*,(select count(*) from f where f.id=d.id and sqrt((f.x-mx)*(f.x-mx)+(f.y-my)*(f.y-my))<25) n,
 (select min(sqrt((f.x-sx)*(f.x-sx)+(f.y-sy)*(f.y-sy))) from f where f.id=d.id) spotyd,(select min(sqrt((f.x-mx)*(f.x-mx)+(f.y-my)*(f.y-my))) from f where f.id=d.id) hereyd,
 sqrt((sx-mx)*(sx-mx)+(sy-my)*(sy-my)) straight from d;
create temp table p as select e.id,pool.x,pool.y,pool.t0>e.t-1000 coming from e join pool on pool.i=e.i and pool.t0<=e.t and pool.t0>e.t-21000 and sqrt((pool.x-e.mx)*(pool.x-e.mx)+(pool.y-e.my)*(pool.y-e.my))<22;
create index temp.ppi on p(id);
create temp table out as select * from e where n>=2 and spotyd>5.5;
create temp table cand as with recursive a(k) as (select 0 union all select k+1 from a where k<23), r(q) as (select 1 union all select q+1 from r where q<14)
 select o.id,q,o.mx+q*cos(k*pi()/12) x,o.my+q*sin(k*pi()/12) y,o.mx,o.my from out o,a,r where q<=o.straight+14;
delete from cand where not exists(select 1 from f where f.id=cand.id and sqrt((f.x-cand.x)*(f.x-cand.x)+(f.y-cand.y)*(f.y-cand.y))<=4.25);
delete from cand where exists(select 1 from p where p.id=cand.id and sqrt((p.x-cand.x)*(p.x-cand.x)+(p.y-cand.y)*(p.y-cand.y))<=5.6);
create temp table walk as with recursive s(k) as (select 0 union all select k+1 from s where k<28)
 select cand.rowid c,k,exists(select 1 from p where p.id=cand.id and not coming and sqrt((p.x-(mx+(x-mx)*k*0.5/q))*(p.x-(mx+(x-mx)*k*0.5/q))+(p.y-(my+(y-my)*k*0.5/q))*(p.y-(my+(y-my)*k*0.5/q)))<=4) wet from cand,s where k*0.5<=q;
create temp table run as select c,g,count(*)*0.5 yd from (select c,k,wet,k-row_number() over(partition by c,wet order by k) g from walk) where wet group by c,g;
create temp table best as select cand.id,min(q) any_yd,min(case when not exists(select 1 from run where run.c=cand.rowid and yd>5.9) then q end) free_yd,
 min(case when not exists(select 1 from run where run.c=cand.rowid and g<>-1 ) then q end) dry_yd from cand group by cand.id;
create temp table back as select o.id,min(s.t)-o.t ms from out o join member_sample s on s.guid=o.guid and s.t>o.t and s.t<o.t+15000
 where exists(select 1 from creature_sample c where c.instance_id=o.i and c.t between s.t-1100 and s.t and c.hp>0 and c.target is not null and sqrt((c.x-s.x)*(c.x-s.x)+(c.y-s.y)*(c.y-s.y))<=550) group by o.id;
.headers on
.mode column
select e.spec,count(*) dodges,sum(n>=2) at_pack,sum(n>=2 and spotyd>5.5) place_out,sum(n>=2 and spotyd>5.5 and hereyd<=5.5) from_reach,
 sum(n>=2 and spotyd>5.5 and any_yd is not null) reach_place,sum(n>=2 and spotyd>5.5 and any_yd<straight) nearer,sum(n>=2 and spotyd>5.5 and free_yd<straight) nearer_free,
 sum(n>=2 and spotyd>5.5 and free_yd<=straight+10) free_within_10yd,round(sum(case when free_yd<=straight+10 and n>=2 and spotyd>5.5 then min(coalesce(ms,15000),15000) end)/1000.0) sec_out
 from e left join best using(id) left join back using(id) group by 1;
select ch,count(*) place_out,sum(free_yd<=straight+10) free_within_10,sum(free_yd<=straight+10 and (dry_yd is null or dry_yd>free_yd+1)) of_them_through_a_pool,round(avg(straight),1) yd,round(avg(free_yd),1) free_yd,round(avg(ms)/1000,1) s_out from out left join best using(id) left join back using(id) group by 1;
-- The places within 10 yd, by what kept the member from the one in reach.
create temp table u as select o.*,free_yd,dry_yd,ms from out o join best using(id) left join back using(id) where free_yd<=straight+10;
select case when dry_yd is null or dry_yd>free_yd+1 then 'through a pool' when spec=65 then 'melee healer' when spotyd<7 then 'place 5.5-7 yd from a creature' else 'other' end why,
 count(*) n,round(avg(straight),1) yd,round(avg(free_yd),1) free_yd,round(avg(spotyd),1) spotyd,round(sum(min(coalesce(ms,15000),15000))/1000.0) sec_out from u group by 1;
-- The place lane's cost of the best place in reach against the chosen one (walk + 10 + 0.3 a yard past the reach): with 6 yd for each pool crossed and 2 yd
-- for a place in reach of the pack only, and with 6 yd for a walk that ticks and 0.5 yd. The other terms (healer, tank, sleepers, usable paths) are left out.
create temp table cost as select cand.id,q+2+6*(select count(*) from p where p.id=cand.id and sqrt((p.x-cand.mx)*(p.x-cand.mx)+(p.y-cand.my)*(p.y-cand.my))>4
 and exists(select 1 from walk w where w.c=cand.rowid and sqrt((p.x-(mx+(cand.x-mx)*w.k*0.5/q))*(p.x-(mx+(cand.x-mx)*w.k*0.5/q))+(p.y-(my+(cand.y-my)*w.k*0.5/q))*(p.y-(my+(cand.y-my)*w.k*0.5/q)))<=4)) was,
 q+0.5+6*exists(select 1 from run where run.c=cand.rowid and yd>5.9) now from cand;
create temp table cw as with recursive s(k) as (select 0 union all select k+1 from s where k<70)
 select o.id,k,exists(select 1 from p where p.id=o.id and not coming and sqrt((p.x-(mx+(sx-mx)*k*0.5/straight))*(p.x-(mx+(sx-mx)*k*0.5/straight))+(p.y-(my+(sy-my)*k*0.5/straight))*(p.y-(my+(sy-my)*k*0.5/straight)))<=4) wet from out o,s where k*0.5<=straight and straight>0;
create temp table ct as select distinct id from (select id,g,count(*)*0.5 yd from (select id,k,wet,k-row_number() over(partition by id,wet order by k) g from cw) where wet group by id,g) where yd>5.9;
create temp table least as select id,min(was) was,min(now) now from cost group by id;
select spec,count(*) n,sum(was<c) cheaper_was,sum(now<c+t) cheaper_now,sum(was>=c and now<c+t) turned,sum(was<c and now>=c+t) lost from (select 6*(o.id in (select id from ct)) t, o.*,straight+10+0.3*(spotyd-5.5) c from out o) join least using(id) group by 1;
