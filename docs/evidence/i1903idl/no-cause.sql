create temp table n as select u2.*, 
 exists(select 1 from member_aura a where a.guid=u2.guid and a.spell in (446035,227847) and a.what=0 and a.t between t0-4800 and u2.t-1000) bs,
 exists(select 1 from event_row e where e.guid=u2.guid and e.t between t0+100 and u2.t and e.type='cast' and payload like '%out_of_range%') oor3,
 exists(select 1 from event_row e where e.guid=u2.guid and e.t between t0-200 and u2.t and e.type in ('leg','walk','storm_walk','strike_walk') ) wk,
 exists(select 1 from event_row e where e.guid=u2.guid and e.t between t0-200 and u2.t and e.type in ('controller_end') ) ce,
 (select group_concat(distinct json_extract(payload,'$.gate')) from event_row e where e.guid=u2.guid and e.t between t0 and u2.t and e.type='cast' and payload like '%not_cast%') gates
 from u2 where not(unv or dis or gd or oor or thr or wp or dead) and not (pw<350 and sp='Arms' or pw<45 and sp='Feral');
select sp,case when bs then 'bladestorm' when oor3 then 'oor300' when wk then 'walk' when ce then 'controller_end' else 'rest' end k,count(*),sum(t-t0-1400)/1000 s, avg(t-t0) from n group by 1,2 order by 1,4 desc;
select sp,gates,count(*),sum(t-t0-1400)/1000 s from n where not bs and not oor3 group by 1,2 having s>3 order by 1,4 desc;
select sp,s0,sn,count(*) from n where not bs and not oor3 and not wk and not ce and t-t0>2000 group by 1,2,3 having count(*)>2 order by 1,4 desc limit 20;
