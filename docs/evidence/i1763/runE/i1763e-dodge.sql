with e as (select opened_ms o from encounter where id=:ENC),
p as (select guid from encounter_player where encounter=:ENC)
select type, coalesce(json_extract(payload,'$.hazard_spell'), json_extract(payload,'$.spell'), json_extract(payload,'$.trigger')) k, count(*), count(distinct guid)
from event where subsystem='Combat' and ((feature='avoid' and type='hazard') or (feature='encounter' and type='stand_walk' and json_extract(payload,'$.trigger')='hazard'))
 and guid in (select guid from p) and t between (select o from e)+:FROM*1000 and (select o from e)+:TO*1000 group by 1,2 order by 3 desc limit 8;
