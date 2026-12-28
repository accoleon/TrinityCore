create temp table o as select u2.*,exists(select 1 from event_row e where e.guid=u2.guid and e.t between t0+100 and u2.t and e.type='cast' and payload like '%out_of_range%') oor3 from u2 where sp='Arms' and not unv and not dis and not gd and not dead;
delete from o where not oor3;
create temp table h as select o.*, (select group_concat(distinct json_extract(payload,'$.caller')) from event_row e where e.guid=o.guid and e.t between t0-600 and o.t and e.type='leg') l,
 (select json_extract(payload,'$.what')||' '||coalesce(json_extract(payload,'$.name'),json_extract(payload,'$.spell_name'),'') from event_row e where e.guid=o.guid and e.t between t0-600 and o.t and e.type='hazard' and payload not like '%clear%' and payload not like '%walk_%' order by t limit 1) hz from o;
select l,hz,count(*),sum(t-t0-1400)/1000 s from h where l like '%hazard%' or l like '%carried%' group by 1,2 order by 4 desc limit 14;
.print closest engaged creature at mid, and count within 7 of member
select l like '%carried%' car, count(*), sum((select min((a.x-cs.x)*(a.x-cs.x)+(a.y-cs.y)*(a.y-cs.y)) from member_sample a join creature_sample cs on cs.instance_id=h.inst and cs.t between a.t-300 and a.t+300 and cs.hp>0 and cs.target>0 where a.guid=h.guid and a.t between (h.t0+h.t)/2-500 and (h.t0+h.t)/2+500) between 0 and 49*10000) within7,
 sum((select count(distinct cs.unit) from creature_sample cs where cs.instance_id=h.inst and cs.t between (h.t0+h.t)/2-600 and (h.t0+h.t)/2+600 and cs.hp>0 and cs.target>0)=1) lone from h where l like '%hazard%' or l like '%carried%' group by 1;
