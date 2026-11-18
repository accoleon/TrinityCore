-- Item 1105 stage 3. sqlite3 -header -column bots-events-stage3.sqlite < walks.sql   (RAW-WINDOWS.md names the file)
-- Walks: burst4.sh's regression walks c (Fanley), d (Halsey), f (Kevyn), h (Yves), ipp = i'' (Phillip) and fh (Waylen, the
-- face-hold fight in Jangolode Mine); dun = the all-bot Shadowfang Keep party (LFGDungeons 8, map 33) on the instance route.
-- Times are UTC (PST = UTC-8). The windows are filled in below (win); run_id is the event log's run (one per boot).
CREATE TEMP TABLE win(label TEXT, run INTEGER, t0 INTEGER, t1 INTEGER);
.read windows.sql
CREATE TEMP TABLE w(name TEXT, walk TEXT);
INSERT INTO w VALUES ('Fanley','c'),('Halsey','d'),('Kevyn','f'),('Yves','h'),('Phillip','ipp'),('Waylen','fh');
CREATE TEMP VIEW ev AS SELECT win.label, w.walk, b.name, e.* FROM event e JOIN bot b ON b.guid=e.guid JOIN w ON w.name=b.name
  JOIN win ON e.run_id=win.run WHERE e.t BETWEEN win.t0 AND win.t1 AND win.label NOT LIKE 'dun-%'
  AND NOT (win.label='fixed-h2' AND w.walk<>'h');   -- fixed-h2 is walk h alone (the others are the dungeon party)
CREATE TEMP VIEW dev AS SELECT win.label, b.name, e.* FROM event e JOIN bot b ON b.guid=e.guid
  JOIN win ON e.run_id=win.run WHERE e.t BETWEEN win.t0 AND win.t1 AND win.label LIKE 'dun-%';

-- 1. Each regression walk's last outcome rows: moveto results, trip closes, step done/failed.
SELECT label, walk, strftime('%H:%M:%S', t/1000, 'unixepoch') AS utc, feature, type,
  coalesce(json_extract(payload,'$.outcome'), json_extract(payload,'$.reason'), '') AS what, round(x,1) AS x, round(y,1) AS y, round(z,1) AS z
FROM ev WHERE walk <> 'fh' AND ((feature='moveto' AND type='result') OR (feature='executor' AND type='trip_close') OR (feature='step' AND type IN ('done','failed')))
ORDER BY label, walk, id;

-- 2. Stalls per walk: watchdog fires, hop_failed, island recovery.
SELECT label, walk, feature, type, COUNT(*) AS n FROM ev
WHERE (type='watchdog' AND json_extract(payload,'$.change')='fired') OR type IN ('island_recovery','hop_failed') OR (type='trip_close' AND json_extract(payload,'$.outcome')='hop_failed')
GROUP BY label, walk, feature, type ORDER BY label, walk;

-- 3. Steer legs and the longest run of consecutive legs to one end (leg end rounded to the yard) per walk.
WITH legs AS (SELECT label, walk, id, round(json_extract(payload,'$.leg_x'),0)||','||round(json_extract(payload,'$.leg_y'),0)||','||round(json_extract(payload,'$.leg_z'),0) AS endp
              FROM ev WHERE feature='steer' AND type='leg'),
     g AS (SELECT label, walk, endp, ROW_NUMBER() OVER (PARTITION BY label, walk ORDER BY id) - ROW_NUMBER() OVER (PARTITION BY label, walk, endp ORDER BY id) AS grp FROM legs)
SELECT label, walk, (SELECT COUNT(*) FROM legs l WHERE l.label=g.label AND l.walk=g.walk) AS legs, MAX(n) AS longest_run_one_end
FROM (SELECT label, walk, endp, grp, COUNT(*) AS n FROM g GROUP BY label, walk, endp, grp) g GROUP BY label, walk ORDER BY label, walk;

-- 4. Face-hold decisions: Combat.spacing.posture strafe_for_cast is a hold that replaced the move (`replaced`: chase_band
-- at cast start, chase_band_mid_cast, engage_chase, away_spline). The fixed builds log the measures (d2, d3, dz and the
-- chase floor: the chase range's minimum plus both hitboxes); a chase-floor hold (chase_band*: floor + 0.5 yd margin,
-- engage_chase: floor) agrees with the core chase (PositionOkay's IsInDist, 3D) when d3 is inside it: `chase_disagrees`
-- counts the holds whose d3 is outside. The baseline rows carry no d2/d3 (NULL). `held_casts` counts the face_hold casts
-- (Combat.rotation.cast): a strafe on nearly every cast is the hold/chase alternation.
SELECT ev.label, walk, json_extract(payload,'$.replaced') AS replaced, COUNT(*) AS n,
  SUM(json_extract(payload,'$.d3') IS NOT NULL) AS measured,
  SUM(json_extract(payload,'$.d3') >= json_extract(payload,'$.chase_floor') + CASE json_extract(payload,'$.replaced') WHEN 'engage_chase' THEN 0 ELSE 0.5 END) AS chase_disagrees,
  round(MAX(json_extract(payload,'$.dz')),1) AS max_dz, round(MIN(json_extract(payload,'$.dz')),1) AS min_dz
FROM ev WHERE feature='spacing' AND type='posture' AND json_extract(payload,'$.what')='strafe_for_cast'
GROUP BY ev.label, walk, replaced ORDER BY ev.label, walk;
SELECT label, walk, COUNT(*) AS held_casts FROM ev WHERE feature='rotation' AND type='cast' AND json_extract(payload,'$.what')='face_hold'
GROUP BY label, walk ORDER BY label, walk;
-- 4b. The chase floor's 2D/3D splits (62a2e3941e on: once per held cast): held = the hold's answer (the 3D test); a split
-- with held 0 is a hold the 2D test would have made while the core chase would not move. Every bot, every window.
SELECT win.label, b.name, json_extract(payload,'$.where') AS at, json_extract(payload,'$.held') AS held, COUNT(*) AS n,
  round(MIN(json_extract(payload,'$.d2')),1) AS min_d2, round(MAX(json_extract(payload,'$.d3')),1) AS max_d3,
  round(MIN(abs(json_extract(payload,'$.dz'))),1) AS min_abs_dz, round(MAX(abs(json_extract(payload,'$.dz'))),1) AS max_abs_dz
FROM event e JOIN bot b ON b.guid=e.guid JOIN win ON e.run_id=win.run AND e.t BETWEEN win.t0 AND win.t1
WHERE e.feature='spacing' AND e.type='posture' AND json_extract(payload,'$.what')='chase_floor_split'
GROUP BY win.label, b.name, at, held ORDER BY win.label, b.name;

-- 5. Dungeon: the leader's route rows. Fixed build: lead.drive route_row_done (how consumed|arrived, dz the leader's
-- height over the row's floor, same_floor OnTargetFloor's answer). Both builds: lead.drive advancing (the anchor walked).
SELECT label, name, strftime('%H:%M:%S', t/1000, 'unixepoch') AS utc, json_extract(payload,'$.result') AS result,
  coalesce(json_extract(payload,'$.how'),'') AS how, coalesce(json_extract(payload,'$.ordinal'),'') AS ord, json_extract(payload,'$.anchor') AS anchor,
  json_extract(payload,'$.source') AS src, round(json_extract(payload,'$.anchor_x'),1) AS ax, round(json_extract(payload,'$.anchor_y'),1) AS ay,
  round(json_extract(payload,'$.anchor_z'),1) AS az, round(json_extract(payload,'$.d2'),1) AS d2, round(json_extract(payload,'$.dz'),1) AS dz,
  json_extract(payload,'$.same_floor') AS same_floor, round(x,1) AS x, round(y,1) AS y, round(z,1) AS z
FROM dev WHERE feature='lead' AND type='drive' ORDER BY label, id;

-- 6. Dungeon: pulls (the boss pull after the chosen rows), run state, watchdog fires and gave-up anchors.
SELECT label, name, strftime('%H:%M:%S', t/1000, 'unixepoch') AS utc, feature, type,
  coalesce(json_extract(payload,'$.result'), json_extract(payload,'$.change'), '') AS what,
  substr(coalesce(json_extract(payload,'$.target'), json_extract(payload,'$.anchor'), json_extract(payload,'$.boss'), ''),1,40) AS target, round(x,1) AS x, round(y,1) AS y, round(z,1) AS z
FROM dev WHERE (feature='lead' AND type IN ('pull','drive') AND coalesce(json_extract(payload,'$.result'),'') <> 'advancing')
  OR (type='watchdog' AND json_extract(payload,'$.change')='fired') OR (feature='run' AND type IN ('start','end','enter','boss'))
ORDER BY label, id LIMIT 200;

-- 7. Dungeon: the leader's height over Baron Ashbury's floor (rows 3/4, z 81.3) and the entrance row 0 (z 76.9) while it
-- stands within 8 yd of them in 2D: a reading above ~84 is the floor over them (z ~100).
SELECT label, name, CASE WHEN (x+256.2)*(x+256.2)+(y-2117.3)*(y-2117.3) <= 64 THEN 'ashbury' ELSE 'entrance' END AS row_at,
  COUNT(*) AS n, round(MIN(z),1) AS min_z, round(MAX(z),1) AS max_z
FROM dev WHERE ((x+256.2)*(x+256.2)+(y-2117.3)*(y-2117.3) <= 64 OR (x+228.2)*(x+228.2)+(y-2111.4)*(y-2111.4) <= 64)
GROUP BY label, name, row_at ORDER BY label, name;
