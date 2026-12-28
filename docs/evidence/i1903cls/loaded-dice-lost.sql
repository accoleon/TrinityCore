.mode list
create temp table r as select a.guid,a.t,a.duration_ms from member_aura a where a.guid in (105,125,145,165) and a.spell=256171 and a.what=2;
create temp table q as select r.*, exists(select 1 from member_aura s where s.guid=r.guid and s.what in (0,1) and s.spell in (1214933,1214934,1214935,1214937) and s.t between r.t-300 and r.t+300) rolled from r;
select rolled,count(*) from q group by 1;
select q.rolled,(select json_extract(x.payload,'$.spell') from event_row x where x.guid=q.guid and x.type='cast_verified' and x.t between q.t-100 and q.t+900 order by x.t limit 1) sp,count(*) from q group by 1,2 order by 1,3 desc;
select 'dmg',(select group_concat(distinct d.spell) from damage_done d where d.guid=q.guid and d.t between q.t-60 and q.t+60),count(*) from q where rolled=0 group by 2 order by 3 desc limit 12;
