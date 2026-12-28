.mode tabs
create temp table s as select guid, t t0, cast(guid/10 as int) g from event_row where feature='replay' and type='start';
select d.spell, d.guid*100000.0+(d.t-(select min(t0) from s where abs(s.guid-d.guid)<10 and cast((s.guid-96)/5 as int)=cast((d.guid-96)/5 as int)))/1000.0, d.amount+coalesce(d.absorbed,0), (d.flags&2)>0
from damage_done d where d.spell in (845,315961,446005,1464,1300660,50622,262115,388539,7384,197835,319175,282449,1269560,441144) and d.guid in (98,99,108,109,118,119,128,129)
and d.t-(select min(t0) from s where cast((s.guid-96)/5 as int)=cast((d.guid-96)/5 as int)) between 0 and 95000 order by 1,2;
