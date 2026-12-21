with s as (select substr(b.name,-2) sfx, min(e.t) st from event e join bot b on b.guid=e.guid where e.run_id=:run and b.class=10 and e.feature='pull' and e.type='chain' and json_extract(e.payload,'$.result')='stand' group by 1)
select b.name, e.feature||'/'||e.type, printf('%+.1f',(e.t-s.st)/1000.0), coalesce(json_extract(e.payload,'$.name'), json_extract(e.payload,'$.spell'))
from event e join bot b on b.guid=e.guid join s on s.sfx=substr(b.name,-2)
where e.run_id=:run and ((e.feature='rotation' and e.type='cast' and json_extract(e.payload,'$.spell') in (2825,32182)) or (e.feature in ('consumable','trinket') and e.type='used' and coalesce(json_extract(e.payload,'$.category'),'')!='heal_potion' and coalesce(json_extract(e.payload,'$.category'),'') not in ('flask','food','well_fed','augment_rune','drink')))
and e.t between s.st-40000 and s.st+40000 order by s.sfx, e.t;
