-- Run against the slice's bots-events.sqlite: sqlite3 -header <db> < walks.sql
-- Watchdog changes per bot on the fixed run (the last run_id).
SELECT b.name, e.feature, json_extract(e.payload,'$.change') AS change, COUNT(*) AS n
FROM event e JOIN bot b ON b.guid=e.guid
WHERE e.type='watchdog' AND e.run_id=(SELECT MAX(run_id) FROM event) GROUP BY 1,2,3;
-- Walk a: Tavrel's routed trip 3, Trade District street -> Dungar Longdrink 352 (-8835.29, 490.40, 109.7) through nav link 5.
SELECT e.id, e.type, round(e.z,2) AS z, json_extract(payload,'$.change') AS change, json_extract(payload,'$.measure') AS measure,
  round(json_extract(payload,'$.progress'),1) AS progress, round(json_extract(payload,'$.best'),1) AS best
FROM event e JOIN bot b ON b.guid=e.guid
WHERE b.name='Tavrel' AND e.run_id=(SELECT MAX(run_id) FROM event) AND e.feature='executor' AND json_extract(payload,'$.trip_no')=3
  AND e.type IN ('hop_open','watchdog','hop_done','trip_close');
-- Walk a: distinct steer leg end points of that trip (ids 5561-5790).
SELECT COUNT(*) AS legs, COUNT(DISTINCT round(json_extract(payload,'$.leg_x'),0)||','||round(json_extract(payload,'$.leg_y'),0)||','||round(json_extract(payload,'$.leg_z'),0)) AS distinct_ends
FROM event e JOIN bot b ON b.guid=e.guid WHERE b.name='Tavrel' AND e.id BETWEEN 5561 AND 5790 AND e.feature='steer' AND e.type='leg';
-- Walks b, c: moveto starts, steer legs and results.
SELECT b.name, e.id, e.feature, e.type, round(e.x,2) AS x, round(e.y,2) AS y, round(e.z,2) AS z, json_extract(payload,'$.dst_z') AS dst_z,
  json_extract(payload,'$.leg') AS leg, json_extract(payload,'$.leg_z') AS leg_z, json_extract(payload,'$.outcome') AS outcome
FROM event e JOIN bot b ON b.guid=e.guid
WHERE ((b.name='Fanley' AND e.id BETWEEN 6270 AND 6346) OR (b.name='Gwenrik' AND e.id > 7168))
  AND ((e.feature='steer' AND e.type IN ('moveto','leg','nav_link')) OR (e.feature='moveto' AND e.type IN ('start','result')) OR (e.feature='navlink'));
