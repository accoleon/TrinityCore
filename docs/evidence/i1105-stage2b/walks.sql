-- Item 1105 stage 2b. sqlite3 -header -column bots-events-stage2b.sqlite < walks.sql
-- Walk names: ip = i' (Jayson, moveto fly into Jangolode Mine, burst3.sh's i2), ipp = i'' (Phillip, Westfall guide step 16,
-- use 57761 at the Jangolode Mine Spell Focus 203957, from the hill over it, burst3.sh's i3). Times are UTC (PST = UTC-8).
-- dev-3 = 010ff5d850 (run_id 4, banner b7a3265c6e0d+: built before its commit), the first full burst: i' flipped between
-- wide_path legs and bearing legs (the way refused at the mine's mouth for the mounted bot, head_hit), i'' staged too early.
-- Windows: baseline = the bots tip f1c50c657d4b (run_id 1: the burst of 01:19:14, i'' restaged alone at 01:21:03 -
-- the first staging walked i'' in from the mine's mouth, see burst3.sh); fixed = 010ff5d850 (run_id 4, the build banner
-- reads b7a3265c6e0d+: built from that tree before its commit; the burst of 01:37:36). run_id 2 (97ac50959e) and 3
-- (b7a3265c6e) are the development windows for i' and i'' (the wide way refused above_ground; the re-flights).
CREATE TEMP TABLE win(label TEXT, run INTEGER, t0 INTEGER, t1 INTEGER);
INSERT INTO win SELECT 'baseline', 1, strftime('%s','2026-11-18 01:19:14')*1000, strftime('%s','2026-11-18 01:21:00')*1000;
INSERT INTO win SELECT 'baseline-ipp', 1, strftime('%s','2026-11-18 01:21:03')*1000, strftime('%s','2026-11-18 01:24:00')*1000;
INSERT INTO win SELECT 'dev-1', 2, strftime('%s','2026-11-18 01:29:59')*1000, strftime('%s','2026-11-18 01:33:00')*1000;
INSERT INTO win SELECT 'dev-2', 3, strftime('%s','2026-11-18 01:33:25')*1000, strftime('%s','2026-11-18 01:36:30')*1000;
INSERT INTO win SELECT 'dev-3', 4, strftime('%s','2026-11-18 01:37:36')*1000, strftime('%s','2026-11-18 01:48:00')*1000;
-- final = the branch's code tip 43766cda47 (run_id 5, banner 43766cda4771, clean): the acceptance window, the burst of 01:41:25.
INSERT INTO win SELECT 'final', 5, strftime('%s','2026-11-18 01:41:25')*1000, strftime('%s','2026-11-18 01:52:00')*1000;
CREATE TEMP TABLE w(name TEXT, walk TEXT);
INSERT INTO w VALUES ('Korban','a2'),('Wghunt','b'),('Fanley','c'),('Halsey','d'),('Kevyn','f'),('Yves','h'),('Jayson','ip'),('Phillip','ipp');
CREATE TEMP VIEW ev AS SELECT win.label, w.walk, b.name, e.* FROM event e JOIN bot b ON b.guid=e.guid JOIN w ON w.name=b.name
  JOIN win ON e.run_id=win.run WHERE e.t BETWEEN win.t0 AND win.t1
  AND NOT (win.label='baseline' AND w.walk='ipp') AND NOT (win.label='baseline-ipp' AND w.walk<>'ipp');   -- i'' baseline is its own window

-- 1. Each walk's last outcome rows: moveto results, trip closes, step done/failed.
SELECT label, walk, strftime('%H:%M:%S', t/1000, 'unixepoch') AS utc, feature, type,
  coalesce(json_extract(payload,'$.outcome'), json_extract(payload,'$.reason'), '') AS what, round(x,1) AS x, round(y,1) AS y, round(z,1) AS z
FROM ev WHERE (feature='moveto' AND type='result') OR (feature='executor' AND type='trip_close') OR (feature='step' AND type IN ('done','failed'))
ORDER BY label, walk, id;

-- 2. i' and i'': arrival against the target - the moveto result (Jayson) and the quest walk hop_done/trip_close (Phillip):
-- 2D and dz to (-9839.7, 1399.0, 37.3) for i', to the Spell Focus (-9848.7, 1390.3, 38.5) for i''.
SELECT label, walk, strftime('%H:%M:%S', t/1000, 'unixepoch') AS utc, type, coalesce(json_extract(payload,'$.outcome'),'') AS outcome,
  round(x,1) AS x, round(y,1) AS y, round(z,1) AS z,
  round(CASE walk WHEN 'ip' THEN sqrt((x+9839.7)*(x+9839.7)+(y-1399.0)*(y-1399.0)) ELSE sqrt((x+9848.69)*(x+9848.69)+(y-1390.31)*(y-1390.31)) END,1) AS d2,
  round(z - CASE walk WHEN 'ip' THEN 37.3 ELSE 38.48 END,1) AS dz
FROM ev WHERE walk IN ('ip','ipp') AND ((feature='moveto' AND type='result') OR type IN ('hop_done','trip_close')) ORDER BY label, walk, id;

-- 3. Stalls: watchdog fires, hop_failed, island recovery (per walk).
SELECT label, walk, feature, type, COUNT(*) AS n FROM ev
WHERE (type='watchdog' AND json_extract(payload,'$.change')='fired') OR type IN ('island_recovery','hop_failed') OR (type='trip_close' AND json_extract(payload,'$.outcome')='hop_failed')
GROUP BY label, walk, feature, type ORDER BY label, walk;

-- 4. Steer legs and the longest run of consecutive legs to one end (leg end rounded to the yard) per walk.
WITH legs AS (SELECT label, walk, id, round(json_extract(payload,'$.leg_x'),0)||','||round(json_extract(payload,'$.leg_y'),0)||','||round(json_extract(payload,'$.leg_z'),0) AS endp
              FROM ev WHERE feature='steer' AND type='leg'),
     g AS (SELECT label, walk, endp, ROW_NUMBER() OVER (PARTITION BY label, walk ORDER BY id) - ROW_NUMBER() OVER (PARTITION BY label, walk, endp ORDER BY id) AS grp FROM legs)
SELECT label, walk, (SELECT COUNT(*) FROM legs l WHERE l.label=g.label AND l.walk=g.walk) AS legs, MAX(n) AS longest_run_one_end
FROM (SELECT label, walk, endp, grp, COUNT(*) AS n FROM g GROUP BY label, walk, endp, grp) g GROUP BY label, walk ORDER BY label, walk;

-- 5. i' and i'': the steer legs' plans (far_plan wide_path is the wider search's way) and the blocked rows' tries.
SELECT label, walk, type, coalesce(json_extract(payload,'$.far_plan'),'') AS plan, COUNT(*) AS n,
  substr(MIN(coalesce(json_extract(payload,'$.tries'),'')),1,110) AS a_tries
FROM ev WHERE walk IN ('ip','ipp') AND feature='steer' AND type IN ('leg','blocked') GROUP BY label, walk, type, plan ORDER BY label, walk;

-- 6. i': flight legs (a second launch after the first landing is a re-fly).
SELECT label, walk, strftime('%H:%M:%S', t/1000, 'unixepoch') AS utc, json_extract(payload,'$.result') AS result, round(x,1) AS x, round(y,1) AS y, round(z,1) AS z,
  substr(coalesce(json_extract(payload,'$.why'),''),1,60) AS why FROM ev WHERE feature='flight' AND type='leg' AND walk='ip' ORDER BY label, id;
