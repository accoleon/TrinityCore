with e as (select id, opened_ms o from encounter where id=:ENC),
p as (select guid from encounter_player where encounter=:ENC),
d as (select ev.t, ev.guid, json_extract(payload,'$.target_guid') g, json_extract(payload,'$.target') n, json_extract(payload,'$.amount') a from event ev where ev.subsystem='Combat' and ev.feature='damage' and ev.type in ('done','white','pet_white') and ev.guid in (select guid from p) and ev.t between (select o from e)+40000 and (select o from e)+160000)
select (d.t-(select o from e))/5000*5 w,
 round(sum(case when n='Echo of Jawae' and g like '%'||:E1 then a else 0 end)/1e6,2) e1,
 count(distinct case when n='Echo of Jawae' and g like '%'||:E1 then guid end) n1,
 round(sum(case when n='Echo of Jawae' and g like '%'||:E2 then a else 0 end)/1e6,2) e2,
 count(distinct case when n='Echo of Jawae' and g like '%'||:E2 then guid end) n2,
 round(sum(case when n like 'Nek%' then a else 0 end)/1e6,2) boss,
 round(sum(case when n like 'Restless%' then a else 0 end)/1e6,2) amani,
 count(distinct case when n like 'Restless%' then guid end) na
from d group by 1 order by 1;
