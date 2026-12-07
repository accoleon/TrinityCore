-- sqlite3 -readonly stacks/active/i603/logs/worldserver/bots-events.sqlite < telemetry.sql
-- The evidence boot: the pool (Max 26) logged the staged bots in at 2026-12-07 20:42:42 UTC.
.headers on
.mode list
SELECT 'handoffs' AS what, COUNT(*) AS n, COUNT(DISTINCT e.guid) AS bots, MIN(e.level) AS min_level, MAX(e.level) AS max_level
  FROM event e WHERE e.subsystem='Guide' AND e.feature='selection' AND e.type='handoff' AND e.t > strftime('%s','2026-12-07 20:42:30')*1000;
SELECT e.id, strftime('%H:%M:%S',e.t/1000,'unixepoch') AS utc, b.name, e.level, e.payload
  FROM event e JOIN bot b ON b.guid=e.guid WHERE e.subsystem='Guide' AND e.feature='selection' AND e.type='handoff'
   AND e.t > strftime('%s','2026-12-07 20:42:30')*1000 ORDER BY e.id;
SELECT 'control' AS what, e.id, strftime('%H:%M:%S',e.t/1000,'unixepoch') AS utc, e.feature||'.'||e.type AS event, e.level, substr(e.payload,1,220) AS payload
  FROM event e JOIN bot b ON b.guid=e.guid WHERE b.name='Phillip' AND e.subsystem='Guide' AND e.feature='selection'
   AND e.t > strftime('%s','2026-12-07 20:42:30')*1000 ORDER BY e.id;
SELECT 'queued_roles' AS what, json_extract(e.payload,'$.role') AS role, COUNT(*) AS bots, json_extract(e.payload,'$.lfg_dungeon') AS lfg_dungeon,
       json_extract(e.payload,'$.difficulty') AS difficulty, json_extract(e.payload,'$.by_queue') AS by_queue
  FROM event e WHERE e.subsystem='Group' AND e.feature='finder' AND e.type='queue' AND json_extract(e.payload,'$.result')='queued'
   AND e.t > strftime('%s','2026-12-07 20:42:30')*1000 GROUP BY 2;
SELECT 'proposal' AS what, json_extract(e.payload,'$.result') AS result, COUNT(*) AS bots, json_extract(e.payload,'$.lfg_dungeon') AS lfg_dungeon,
       json_extract(e.payload,'$.map') AS map, json_extract(e.payload,'$.difficulty') AS difficulty, json_extract(e.payload,'$.group_size') AS group_size
  FROM event e WHERE e.subsystem='Group' AND e.feature='finder' AND e.type='proposal' AND e.t > strftime('%s','2026-12-07 20:42:30')*1000 GROUP BY 2;
SELECT 'entered' AS what, COUNT(DISTINCT e.guid) AS bots, e.map, json_extract(e.payload,'$.difficulty') AS difficulty, json_extract(e.payload,'$.group') AS grp,
       json_extract(e.payload,'$.instance_id') AS instance_id, MIN(strftime('%H:%M:%S',e.t/1000,'unixepoch')) AS first_utc
  FROM event e WHERE e.subsystem='Group' AND e.feature='run' AND e.type='enter' AND e.t > strftime('%s','2026-12-07 20:42:30')*1000 GROUP BY e.map;
SELECT 'run' AS what, e.id, strftime('%H:%M:%S',e.t/1000,'unixepoch') AS utc, b.name, e.feature||'.'||e.type AS event, substr(e.payload,1,330) AS payload
  FROM event e JOIN bot b ON b.guid=e.guid WHERE e.map=3004 AND e.t > strftime('%s','2026-12-07 20:42:30')*1000
   AND ((e.subsystem='Guide' AND e.feature='step' AND e.type IN ('anchored','open') AND json_extract(e.payload,'$.step')=0)
     OR (e.subsystem='Group' AND e.feature='pull' AND e.type='pull' AND json_extract(e.payload,'$.result')='pulling'))
 ORDER BY e.id;
