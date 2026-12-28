create temp table f as select guid,t,spell,what,lead(t) over (partition by guid order by t) t2 from member_aura where run_id=3 and guid in (104,124,144,164) and spell=5487 and what in (0,2);
create temp table b as select guid,t,t2,(t2-t)/1000.0 d from f where what=0;
.print stints by length
select case when d<1.5 then '<1.5' when d<3 then '1.5-3' when d<6 then '3-6' when d<12 then '6-12' else '12+' end k,count(*),round(sum(d)) from b group by 1;
.print what is cast in stints of 3 s and more
select json_extract(payload,'$.spell') s,count(*) from b join event_row e on e.guid=b.guid and e.t between b.t+50 and b.t2+400 and e.type='cast_verified' where d>=3 group by 1 order by 2 desc limit 12;
.print not_cast there
select json_extract(payload,'$.gate')||' '||json_extract(payload,'$.spell') s,count(*) from b join event_row e on e.guid=b.guid and e.t between b.t+50 and b.t2+400 and e.type='cast' and payload like '%not_cast%' where d>=3 group by 1 order by 2 desc limit 12;
.print combat: damage done within the stint?
select round(sum(d)),sum((select count(*) from damage_done x where x.guid=b.guid and x.t between b.t and b.t2)>2) from b where d>=3;
