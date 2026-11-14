-- The staged 5-member run (Party-0-000000000002, instance 2, start t0 = 1794643267589): every pull row, the
-- gather rows, the drive/end/leave rows and the combat deaths, seconds from the run start, key fields only.
select round((e.t-1794643267589)/1000.0,1) s, b.name, e.subsystem||'.'||e.feature||'.'||e.type ev, round(e.x,1) x, round(e.y,1) y,
  coalesce(json_extract(payload,'$.result'),json_extract(payload,'$.killer_name'),json_extract(payload,'$.how'),json_extract(payload,'$.rule'),json_extract(payload,'$.what')) result,
  json_extract(payload,'$.picker') picker, json_extract(payload,'$.name') name, json_extract(payload,'$.pack') pack,
  round(json_extract(payload,'$.target_x'),1) tx, round(json_extract(payload,'$.target_y'),1) ty,
  coalesce(json_extract(payload,'$.ended_by'), json_extract(payload,'$.attackers'), json_extract(payload,'$.straggler'), json_extract(payload,'$.kills')) extra
from event e left join bot b on b.guid=e.guid
where e.t between 1794643267589 and 1794643267589+831400
  and ((e.subsystem='Group' and json_extract(e.payload,'$.instance_id')=2
        and (e.feature in ('run','wipe') or (e.feature='pull' and e.type='pull') or (e.feature='lead' and e.type in ('regroup','drive') and json_extract(e.payload,'$.result') not in ('guide_end','strung_out'))))
    or (e.subsystem='Combat' and e.feature='death'))
  and not (e.feature='run' and e.type in ('enter','sync'))
order by e.t;
