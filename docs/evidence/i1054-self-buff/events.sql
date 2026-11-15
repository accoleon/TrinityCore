-- Item 1054: the self-buff use events of the slice run (bots-events.sqlite, run 3 = the fixed build after the
-- 26116 staging). Run: sqlite3 -readonly <slice>/logs/worldserver/bots-events.sqlite < events.sql
.headers on
.mode list
SELECT 'counts' AS q, b.name, json_extract(e.payload,'$.kind') AS kind, json_extract(e.payload,'$.result') AS result, count(*) AS n
FROM event e JOIN bot b ON b.guid = e.guid
WHERE e.run_id = 3 AND e.feature = 'interact' AND e.type = 'use' AND json_extract(e.payload,'$.kind') LIKE 'self_buff%'
GROUP BY 2, 3, 4 ORDER BY 2, 3, 4;
SELECT 'uses' AS q, e.id, strftime('%H:%M:%f', e.t/1000.0, 'unixepoch', '-8 hours') AS pst, b.name,
  json_extract(e.payload,'$.step') AS step, json_extract(e.payload,'$.kind') AS kind, json_extract(e.payload,'$.result') AS result,
  json_extract(e.payload,'$.cast_result') AS cast_result, json_extract(e.payload,'$.area') AS area,
  round(json_extract(e.payload,'$.x'),1) AS x, round(json_extract(e.payload,'$.y'),1) AS y, round(json_extract(e.payload,'$.z'),1) AS z
FROM event e JOIN bot b ON b.guid = e.guid
WHERE e.run_id = 3 AND e.feature = 'interact' AND e.type = 'use' AND json_extract(e.payload,'$.kind') LIKE 'self_buff%'
  AND json_extract(e.payload,'$.result') IN ('used', 'cast_failed', 'gave_up')
ORDER BY e.id;
SELECT 'flow' AS q, e.id, strftime('%H:%M:%f', e.t/1000.0, 'unixepoch', '-8 hours') AS pst, b.name,
  e.subsystem || '.' || e.feature || '.' || e.type AS event, round(e.x,1) AS x, round(e.y,1) AS y, round(e.z,1) AS z,
  coalesce(json_extract(e.payload,'$.trigger'), json_extract(e.payload,'$.quest'), json_extract(e.payload,'$.killer_name'), json_extract(e.payload,'$.how'), json_extract(e.payload,'$.reason')) AS detail,
  json_extract(e.payload,'$.what') AS what, json_extract(e.payload,'$.step') AS step
FROM event e JOIN bot b ON b.guid = e.guid
WHERE e.run_id = 3 AND b.name IN ('Halsey', 'Fanley')
  AND ((e.feature = 'navlink' AND json_extract(e.payload,'$.trigger') = 5994)
    OR (e.feature = 'quest' AND e.type IN ('objectives_done', 'turned_in') AND json_extract(e.payload,'$.quest') = 26290)
    OR e.feature = 'death' OR (e.feature = 'step' AND e.type = 'failed') OR e.type = 'staged')
ORDER BY e.id;
SELECT 'failures' AS q, e.run_id, b.name, json_extract(e.payload,'$.reason') AS reason, json_extract(e.payload,'$.step') AS step, count(*) AS n
FROM event e JOIN bot b ON b.guid = e.guid
WHERE e.feature = 'step' AND e.type = 'failed' AND b.name IN ('Halsey', 'Fanley') GROUP BY 2, 3, 4, 5 ORDER BY 2, 3;
