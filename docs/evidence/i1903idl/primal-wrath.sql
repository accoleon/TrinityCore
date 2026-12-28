create temp table f as select e.guid,e.t,cast(json_extract(payload,'$.spell') as int) s,json_extract(payload,'$.points_before') p from event_row e where run_id=3 and guid in (104,124,144,164) and type='cast_verified' and json_extract(payload,'$.spell') in (22568,441591,1079,285381,1822,106785,5221);
create temp table b as select f.*,(select max(t) from f x where x.guid=f.guid and x.s=285381 and x.t<f.t) lp,
 (select count(distinct cs.unit) from member_sample a join creature_sample cs on cs.instance_id=sp.inst and cs.t between a.t-600 and a.t+600 and cs.hp>0 and cs.target>0 where a.guid=f.guid and a.t between f.t-600 and f.t+600 and (a.x-cs.x)*(a.x-cs.x)+(a.y-cs.y)*(a.y-cs.y)<900*900) n,
 (select count(distinct cs.unit) from creature_sample cs where cs.instance_id=sp.inst and cs.t between f.t-1100 and f.t+1100 and cs.hp>0 and cs.target>0) eng from f join sp using(guid);
.print 5 point finishers other than Primal Wrath: near creatures x seconds since the last Primal Wrath: count, mean engaged
select case when n<2 then '0-1' when n=2 then '2' when n<5 then '3-4' when n<8 then '5-7' else '8+' end nb, case when t-lp<5500 then '<5.5' when t-lp<8000 then '5.5-8' when t-lp<12000 then '8-12' else '12+' end since,count(*),round(avg(eng),1),round(avg(1.0*n/eng),2) from b where s in (22568,441591,1079) and p>=5 group by 1,2;
.print builders by near creatures
select case when n<2 then '0-1' when n=2 then '2' when n<5 then '3-4' when n<8 then '5-7' else '8+' end nb,sum(s=1822) rake,sum(s=106785) swipe,sum(s=5221) shred,sum(s=285381) pw from b group by 1;
