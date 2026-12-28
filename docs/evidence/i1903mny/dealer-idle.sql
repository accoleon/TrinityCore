.mode tabs
create temp table ks as select instance_id i, started_ms sm from keystone_run;
create temp table big as select instance_id i,t/1000 s from damage_done group by 1,2 having count(distinct target)>=4;
create temp table dl as select instance_id i, guid g from damage_done group by 1,2 having sum(amount)>4e8;
create temp table own as select distinct instance_id i,guid g,t/1000 s from damage_done;
create index oi on own(i,g,s);
create temp table idle as select b.i,d.g,b.s from big b join dl d on d.i=b.i left join own o on o.i=b.i and o.g=d.g and o.s=b.s where o.s is null;
create temp table isl as select *, s-row_number() over (partition by i,g order by s)*1 k from idle;
create temp table st as select i,g,min(s) a,max(s) b,count(*) n from (select *, sum(brk) over (partition by i,g order by s) grp from (select *, case when s-lag(s) over (partition by i,g order by s)<=3 then 0 else 1 end brk from idle)) group by i,g,grp having count(*)>=9;
create temp table fr as select st.*, (select cast(sqrt((m.x-q.x)*(m.x-q.x)+(m.y-q.y)*(m.y-q.y))/100 as int) from member_sample m join member_sample q on q.instance_id=m.instance_id and q.t between m.t-600 and m.t+600 and q.guid=(select guid from damage_taken where instance_id=st.i group by 1 order by count(*) desc limit 1) where m.guid=st.g and m.t between (a+b)*500 and (a+b)*500+2000 limit 1) yd from st; select case when yd>=100 then '100+ yd' when yd>=30 then '30-99 yd' else 'under 30 yd' end k, count(*), sum(b-a+1) from fr group by 1;
select 'total idle s in stretches', sum(b-a+1), count(*) from st;
