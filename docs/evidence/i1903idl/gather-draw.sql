select k,guid,sp,count(*),sum(t-t0-1400)/1000 from u where gd group by 1,2;
create temp table m as select u.*, (t0+t)/2 mid from u where gd;
.print long gd gaps: guid,sec,gap,s0,sn, tank dist at refusal, own speed, nearest creature targeting tank yd, count within 8yd of dealer
select guid,(t0-st)/1000 sec,t-t0 gap,s0,sn,
 (select e.t-t0 from event_row e where e.guid=m.guid and e.t between t0+100 and m.t and e.type='cast' and payload like '%gather_draw%' order by e.t limit 1) first_ref,
 (select round(sqrt((a.x-b.x)*(a.x-b.x)+(a.y-b.y)*(a.y-b.y))/100.0) from member_sample a, member_sample b where a.guid=m.guid and b.guid=m.tank and a.t between mid-300 and mid+300 and b.t between a.t-300 and a.t+300 limit 1) tyd,
 (select count(distinct unit) from member_sample a join creature_sample cs on cs.instance_id=m.inst and cs.t between a.t-300 and a.t+300 and cs.hp>0 and cs.target is not null and cs.target<>0 where a.guid=m.guid and a.t between mid-300 and mid+300 and (a.x-cs.x)*(a.x-cs.x)+(a.y-cs.y)*(a.y-cs.y)<800*800) near8,
 (select count(distinct unit) from creature_sample cs where cs.instance_id=m.inst and cs.t between mid-500 and mid+500 and cs.hp>0 and cs.target is not null and cs.target<>0) eng
 from m order by gap desc limit 40;
