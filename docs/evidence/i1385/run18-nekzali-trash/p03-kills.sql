-- Corridor pack kills (P01 99401728-29, P02 99401730-35, P03 99401736-39) and how long before the Nek'zali pull
-- of the same instance; run with sqlite3 -readonly stacks/active/i1385aa/logs/worldserver/bots-events.sqlite
SELECT e.instance_id, e.id AS encounter, datetime(k.t/1000,'unixepoch') AS kill_utc,
       json_extract(k.payload,'$.spawn_id') AS spawn, round((e.opened_ms-k.t)/1000.0,1) AS s_before_pull
FROM event k JOIN encounter e ON e.instance_id = json_extract(k.payload,'$.instance_id') AND e.encounter_id = 3470
WHERE k.subsystem='Group' AND k.feature='pull' AND k.type='kill'
  AND json_extract(k.payload,'$.spawn_id') BETWEEN 99401728 AND 99401739 ORDER BY k.t;
