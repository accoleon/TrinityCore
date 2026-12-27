create temp table c as select e.t,e.guid,k.i,(e.t-k.t0)/1000.0 s,json_extract(payload,'$.spell') sp,json_extract(payload,'$.power_before')/10 rage,json_extract(payload,'$.read_ms') r from event_row e join w on w.guid=e.guid join k on k.i=e.instance_id where e.feature='rotation' and e.type in ('cast_verified','cast_unverified') and e.t between k.t0 and k.t0+481000 and json_extract(payload,'$.spell') in (845,260708,107574,167105,227847,12294,163201,7384,1464,281000,1269383);
create temp table cv as select *, t-coalesce(r,0) c0 from c;
.print casts
select sp,count(*),round(count(*)/14.0,1),round(avg(rage)) from cv group by 1;
create temp table cs as select *,(select stacks from member_aura a where a.guid=cl.guid and a.spell=334783 and a.t<cl.c0+30 and a.t>cl.c0-15000 order by a.t desc,a.id desc limit 1) st,
 (select what from member_aura a where a.guid=cl.guid and a.spell=334783 and a.t<cl.c0+30 and a.t>cl.c0-15000 order by a.t desc,a.id desc limit 1) wh,
 (select what from member_aura a where a.guid=cl.guid and a.spell=260708 and a.t<cl.c0+30 order by a.t desc,a.id desc limit 1) sw,
 c0-(select max(c0) from cv p where p.guid=cl.guid and p.sp=845 and p.c0<cl.c0) gap,
 (select count(*) from cv p where p.guid=cl.guid and p.sp in (163201,281000,7384,12294,1464) and p.c0<cl.c0 and p.c0>coalesce((select max(c0) from cv q where q.guid=cl.guid and q.sp=845 and q.c0<cl.c0),0)) strikes,
 (select count(distinct target) from damage_done d where d.guid=cl.guid and d.t between cl.c0-1500 and cl.c0+1500) tg
 from cv cl where sp=845;
.print cleave: stacks (0 = none/removed), n, gap median-ish, strikes between, sweeping up share, targets
select case when wh is null or wh=2 then 0 else st end z,count(*),round(avg(min(gap,30000))/1000,1),round(avg(strikes),2),round(avg(sw is not null and sw<>2),2),round(avg(tg),1) from cs group by 1;
.print stackless by gap,strikes
select case when gap is null or gap>12000 then 'opens' when strikes=0 then 'no strike since' when sw=2 or sw is null then 'no sweeping' else 'other' end g,count(*),round(avg(tg),1),round(avg(gap)) from cs where wh is null or wh=2 group by 1;
