-- Item 1105 stage 2. sqlite3 -header -column bots-events-stage2.sqlite < walks.sql
-- Windows: baseline = bots tip bfbfca70bbe5 (run_id 1), fixed = the slice branch at 9af414310f (run_id 3): from the burst to
-- the next restart (each window outlasts its slowest walk). A walk starts at its bot's last placement in the burst's first minute (Travel.teleport.teleported, source
-- place) or its moveto start (b, c, i).
CREATE TEMP TABLE win(label TEXT, run INTEGER, t0 INTEGER, t1 INTEGER);
INSERT INTO win SELECT 'baseline', 1, strftime('%s','2026-11-17 22:13:44')*1000, strftime('%s','2026-11-17 22:16:50')*1000;
INSERT INTO win SELECT 'fixed', 3, strftime('%s','2026-11-17 22:23:24')*1000, strftime('%s','2026-11-17 22:28:10')*1000;
-- final = the branch tip a9369b1fd1 (run_id 5; the nav link rule for a bot under its target): Halsey, Phillip and Yves were
-- not yet back online after the restart, so d, e and h have no walk in it.
INSERT INTO win SELECT 'final', 5, strftime('%s','2026-11-17 22:30:52')*1000, strftime('%s','2026-11-17 22:45:52')*1000;
CREATE TEMP TABLE w(name TEXT, walk TEXT);
INSERT INTO w VALUES ('Wgwarr','a1'),('Korban','a2'),('Wghunt','b'),('Fanley','c'),('Halsey','d'),('Phillip','e'),('Kevyn','f'),
  ('Wgmage','g'),('Yves','h'),('Jayson','i'),('Elrond','j');
CREATE TEMP TABLE w0 AS SELECT win.label, w.name, coalesce(
    (SELECT MIN(e.t) FROM event e JOIN bot b ON b.guid=e.guid WHERE b.name=w.name AND e.run_id=win.run AND e.t BETWEEN win.t0 AND win.t0 + 60000
       AND e.feature='moveto' AND e.type='start'),
    (SELECT MAX(e.t) FROM event e JOIN bot b ON b.guid=e.guid WHERE b.name=w.name AND e.run_id=win.run AND e.t BETWEEN win.t0 AND win.t0 + 60000
       AND e.feature='teleport' AND e.type='teleported' AND json_extract(e.payload,'$.source')='place')) AS t0
  FROM win, w;
CREATE TEMP VIEW ev AS SELECT win.label, w.walk, b.name, e.* FROM event e JOIN bot b ON b.guid=e.guid JOIN w ON w.name=b.name
  JOIN win ON e.run_id=win.run JOIN w0 ON w0.label=win.label AND w0.name=b.name WHERE e.t BETWEEN w0.t0 AND win.t1;

-- 1. Each walk's span (first placement/moveto start to its last arrival row) in UTC; PDT/PST is UTC-8.
SELECT label, walk, name, strftime('%H:%M:%S', (SELECT t0 FROM w0 WHERE w0.label=ev.label AND w0.name=ev.name)/1000, 'unixepoch') AS start_utc,
  strftime('%H:%M:%S', MAX(CASE WHEN type IN ('hop_done','trip_close','result') OR (feature='step' AND type='done') THEN t END)/1000, 'unixepoch') AS last_arrival_utc
FROM ev WHERE type IN ('trip_open','start','hop_done','trip_close','result') OR (feature='step' AND type='done') GROUP BY label, walk ORDER BY label, walk;

-- 2. Every walk-hop arrival (executor hop_done of a walk hop) against its hop's point: d2 and dz to (dst_x, dst_y, z_used).
SELECT d.label, d.walk, json_extract(d.payload,'$.trip_no') AS trip, json_extract(d.payload,'$.hop') AS hop,
  round(d.x,1) AS x, round(d.y,1) AS y, round(d.z,1) AS z, round(json_extract(o.payload,'$.z_used'),1) AS dst_z,
  round(sqrt((d.x-json_extract(o.payload,'$.dst_x'))*(d.x-json_extract(o.payload,'$.dst_x'))+(d.y-json_extract(o.payload,'$.dst_y'))*(d.y-json_extract(o.payload,'$.dst_y'))),1) AS d2,
  round(d.z-json_extract(o.payload,'$.z_used'),1) AS dz
FROM ev d JOIN ev o ON o.label=d.label AND o.name=d.name AND o.type='hop_open'
  AND json_extract(o.payload,'$.trip_no')=json_extract(d.payload,'$.trip_no') AND json_extract(o.payload,'$.hop')=json_extract(d.payload,'$.hop')
  AND o.id=(SELECT MAX(id) FROM ev o2 WHERE o2.label=d.label AND o2.name=d.name AND o2.type='hop_open' AND o2.id<d.id)
WHERE d.feature='executor' AND d.type='hop_done' AND json_extract(d.payload,'$.kind')='walk' ORDER BY d.label, d.walk, d.id;

-- 3. Edge hops: the action's position (hop_action) and how the hop closed (hop_done how).
SELECT label, walk, type, json_extract(payload,'$.trip_no') AS trip, json_extract(payload,'$.edge_id') AS edge, round(x,1) AS x, round(y,1) AS y,
  round(z,1) AS z, coalesce(json_extract(payload,'$.how'), substr(json_extract(payload,'$.summary'),1,70)) AS what
FROM ev WHERE feature='executor' AND ((type='hop_action') OR (type='hop_done' AND json_extract(payload,'$.kind')<>'walk')) ORDER BY label, walk, id;

-- 4. moveto results against their target: d2 and dz to (dst_x, dst_y, dst_z).
SELECT label, walk, json_extract(payload,'$.outcome') AS outcome, round(x,1) AS x, round(y,1) AS y, round(z,1) AS z,
  round(json_extract(payload,'$.dst_z'),1) AS dst_z, round(json_extract(payload,'$.d2_left'),1) AS d2, round(z-json_extract(payload,'$.dst_z'),1) AS dz,
  json_extract(payload,'$.legs') AS legs
FROM ev WHERE feature='moveto' AND type='result' ORDER BY label, walk, id;

-- 5. The goto steps after Dungar Longdrink 352 (step 15; g, and a/e) and the Jimb step (f): done rows and their why.
SELECT label, walk, json_extract(payload,'$.step') AS step, round(x,1) AS x, round(y,1) AS y, round(z,1) AS z, json_extract(payload,'$.why') AS why
FROM ev WHERE feature='step' AND type='done' AND ((json_extract(payload,'$.step') IN (14,15) AND walk IN ('a1','a2','e','g')) OR (walk='f' AND json_extract(payload,'$.step')=40))
ORDER BY label, walk, id;

-- 6. Stalls and recoveries: watchdog fires, island recovery, hearth, hop_failed.
SELECT label, walk, feature, type, COUNT(*) AS n FROM ev
WHERE (type='watchdog' AND json_extract(payload,'$.change')='fired') OR type IN ('island_recovery','hop_failed') OR type LIKE '%hearth%'
GROUP BY label, walk, feature, type;

-- 7. Re-issue: legs and distinct leg end points per trip (executor move rows), as stage 1 counted them.
SELECT label, walk, json_extract(payload,'$.trip_no') AS trip, COUNT(*) AS legs,
  COUNT(DISTINCT round(json_extract(payload,'$.end_x'),0)||','||round(json_extract(payload,'$.end_y'),0)||','||round(json_extract(payload,'$.end_z'),0)) AS distinct_ends
FROM ev WHERE feature='executor' AND type='move' GROUP BY label, walk, trip ORDER BY label, walk, trip;

-- 8. Flight legs of walk i (and any other walk bot): launched/refused/landed.
SELECT label, walk, json_extract(payload,'$.how') AS how, json_extract(payload,'$.result') AS result, round(x,1) AS x, round(y,1) AS y, round(z,1) AS z,
  substr(coalesce(json_extract(payload,'$.why'),''),1,60) AS why FROM ev WHERE feature='flight' AND type='leg' AND walk IN ('i','j') ORDER BY label, walk, id;

-- 9. The background pool bots' work in each window (auto mode, goal questing): step done rows per bot.
SELECT win.label, b.name, COUNT(*) AS steps_done FROM event e JOIN bot b ON b.guid=e.guid JOIN win ON e.run_id=win.run AND e.t BETWEEN win.t0 AND win.t1
WHERE e.feature='step' AND e.type='done' AND b.name NOT IN (SELECT name FROM w) GROUP BY win.label, b.name;
