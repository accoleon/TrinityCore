-- Kills in the first 120 s of the staged run, with in_pack and the killer's position.
select round((e.t-1794643267589)/1000.0,3) s, b.name, round(e.x,1) x, round(e.y,1) y, json_extract(payload,'$.name') victim, json_extract(payload,'$.in_pack') in_pack
from event e left join bot b on b.guid=e.guid
where e.subsystem='Group' and e.feature='pull' and e.type='kill' and json_extract(e.payload,'$.instance_id')=2
  and e.t between 1794643267589 and 1794643267589+120000 order by e.t;
