-- Item 1152: burst3.sh (docs/evidence/i1105-stage2b) on the fix (event-log run 4 from its burst at 19:45:54 UTC, label
-- i1152-C, binary 2ff1a7763e98) and on the base Bots sources (run 5, label i1152-base, binary 2ff1a7763e98+ = BotSteer.cpp,
-- BotMgr.cpp, BotQuestMgr.cpp checked out at 4062cbf4ec). sqlite3 -readonly -header -column <events.sqlite> < burst3.sql
CREATE TEMP TABLE win(label TEXT, run INTEGER, t0 INTEGER, t1 INTEGER);
INSERT INTO win SELECT 'fix', 4, strftime('%s','2026-11-23 19:45:54')*1000, strftime('%s','2026-11-23 19:51:00')*1000;
INSERT INTO win SELECT 'base', 5, strftime('%s','2026-11-23 19:52:01')*1000, strftime('%s','2026-11-23 19:57:10')*1000;
CREATE TEMP VIEW ev AS SELECT win.label, b.name, e.* FROM event e JOIN bot b ON b.guid=e.guid JOIN win ON e.run_id=win.run
  WHERE e.t BETWEEN win.t0 AND win.t1 AND b.name IN ('Korban','Wghunt','Fanley','Halsey','Kevyn','Yves','Jayson','Phillip');

-- 1. Per walk: moveto results, trip closes by outcome, steps done/failed, stalls.
SELECT name, label,
  group_concat(CASE WHEN feature='moveto' AND type='result' THEN json_extract(payload,'$.outcome') END) AS moveto,
  sum(feature='executor' AND type='trip_close' AND json_extract(payload,'$.outcome')='arrived') AS trips_arrived,
  sum(feature='executor' AND type='trip_close' AND json_extract(payload,'$.outcome') NOT IN ('arrived','teleported','cleared')) AS trips_other,
  sum(feature='step' AND type='done') AS steps_done, sum(feature='step' AND type='failed') AS steps_failed,
  sum(type='watchdog' AND json_extract(payload,'$.change')='fired') AS watchdog, sum(feature='steer' AND type='leg') AS legs,
  sum(feature='steer' AND type='blocked') AS blocked
FROM ev GROUP BY name, label ORDER BY name, label;

-- 2. The non-arrived trip closes and failed steps.
SELECT label, name, strftime('%H:%M:%S', t/1000, 'unixepoch') AS utc, feature, type,
  coalesce(json_extract(payload,'$.outcome'), json_extract(payload,'$.reason'), '') AS what, round(x,1) AS x, round(y,1) AS y, round(z,1) AS z
FROM ev WHERE (feature='executor' AND type='trip_close' AND json_extract(payload,'$.outcome') NOT IN ('arrived','teleported','cleared'))
  OR (feature='step' AND type='failed') ORDER BY label, name, id;
