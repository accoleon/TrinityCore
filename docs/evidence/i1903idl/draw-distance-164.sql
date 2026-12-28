create temp table me as select t,x,y,target from member_sample where guid=164 and t between (select st from sp where guid=164)+100000 and (select st from sp where guid=164)+150000;
select (me.t-(select st from sp where guid=164))/1000 s,(select round(sqrt((a.x-me.x)*(a.x-me.x)+(a.y-me.y)*(a.y-me.y))/100.0) from member_sample a where a.guid=(select tank from sp where guid=164) and a.t between me.t-300 and me.t+300 limit 1) tank_yd,
(select group_concat(d) from (select round(sqrt((c.x-me.x)*(c.x-me.x)+(c.y-me.y)*(c.y-me.y))/100.0) d from creature_sample c where c.instance_id=(select inst from sp where guid=164) and c.t between me.t-300 and me.t+300 and c.hp>0 and c.target>0 order by d limit 9)) yds,
(select group_concat(s) from c where guid=164 and c.t between me.t-500 and me.t+499) casts
from me where (me.t/1000)%2=0;
