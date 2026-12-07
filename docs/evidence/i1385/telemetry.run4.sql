-- sqlite3 -readonly stacks/active/i1385/logs/worldserver/bots-events.sqlite < telemetry.sql
-- The evidence boot started 2026-12-07 22:19:03 UTC (every query is bounded to it). The encounter rows of the evidence boot (BotEncounter: priority marks, soaks, tank swaps) and the raid's deaths on map 3004.
.headers on
.mode list
SELECT e.type AS encounter_row, COUNT(*) AS n, COUNT(DISTINCT e.guid) AS bots FROM event e
 WHERE e.subsystem='Combat' AND e.feature='encounter' AND e.t > strftime('%s','2026-12-07 22:19:03')*1000 GROUP BY e.type;
SELECT strftime('%H:%M:%S',e.t/1000,'unixepoch') AS utc, b.name, e.type, substr(e.payload,1,260) AS payload
  FROM event e JOIN bot b ON b.guid=e.guid WHERE e.subsystem='Combat' AND e.feature='encounter' AND e.type IN ('priority_mark','tank_swap') AND e.t > strftime('%s','2026-12-07 22:19:03')*1000 ORDER BY e.id;
SELECT strftime('%H:%M:%S',e.t/1000,'unixepoch') AS utc, json_extract(e.payload,'$.marked') AS marked, json_extract(e.payload,'$.caster') AS caster,
       SUM(json_extract(e.payload,'$.role')='soaker') AS soakers, group_concat(b.name) AS bots
  FROM event e JOIN bot b ON b.guid=e.guid WHERE e.subsystem='Combat' AND e.feature='encounter' AND e.type='soak' AND e.t > strftime('%s','2026-12-07 22:19:03')*1000
 GROUP BY json_extract(e.payload,'$.marked'), e.t/10000 ORDER BY e.id;
SELECT 'target_assist' AS what, json_extract(e.payload,'$.target') AS target, json_extract(e.payload,'$.reason') AS reason, COUNT(*) AS n
  FROM event e WHERE e.subsystem='Combat' AND e.feature='target' AND e.type='assist' AND e.map=3004
   AND json_extract(e.payload,'$.target') IN ('Echo of Jawae','Restless Amani') AND e.t > strftime('%s','2026-12-07 22:19:03')*1000 GROUP BY 2,3 ORDER BY 4 DESC;
SELECT 'pet_taunt_autocast' AS what, b.name, json_extract(e.payload,'$.spell') AS spell, COUNT(*) AS n
  FROM event e JOIN bot b ON b.guid=e.guid WHERE e.subsystem='Combat' AND e.feature='rotation' AND e.type='pet_taunt_autocast' AND e.t > strftime('%s','2026-12-07 22:19:03')*1000 GROUP BY b.name, 3;
SELECT 'death' AS what, strftime('%H:%M:%S',e.t/1000,'unixepoch') AS utc, b.name, json_extract(e.payload,'$.killer_name') AS killer
  FROM event e JOIN bot b ON b.guid=e.guid WHERE e.feature='death' AND e.type='died' AND e.map=3004 AND e.t > strftime('%s','2026-12-07 22:19:03')*1000 ORDER BY e.id;
