-- Item 946: one row per boarding click of Crowley's Horse 44427 by a staged rider (Bswar warrior, Bsmag mage).
-- The ride window runs from the boarding click to the rider's first death after it (a death ejects the rider; no
-- rider reached the node-33 eject), else to the run's last event. Counted inside the window: retreat starts,
-- re-clicks of 44427, 14212 credit rows and its last credit value.
-- Run: sqlite3 -readonly -header -column <bots-events.sqlite> < ride-windows.sql
WITH boards AS (
  SELECT e.run_id, e.guid, b.name, e.t AS t0
  FROM event e JOIN bot b ON b.guid = e.guid
  WHERE b.name IN ('Bswar','Bsmag') AND e.subsystem='Guide' AND e.feature='interact' AND e.type='click'
    AND json_extract(e.payload,'$.entry') = 44427
    AND NOT EXISTS (SELECT 1 FROM event p WHERE p.guid=e.guid AND p.run_id=e.run_id AND p.subsystem='Guide'
                    AND p.feature='interact' AND p.type='click' AND json_extract(p.payload,'$.entry')=44427
                    AND p.t < e.t AND p.t > e.t - 30000)),
win AS (
  SELECT bo.*, COALESCE((SELECT MIN(d.t) FROM event d WHERE d.guid=bo.guid AND d.run_id=bo.run_id AND d.t>bo.t0
                         AND d.subsystem='Combat' AND d.feature='death' AND d.type='died'),
                        (SELECT MAX(x.t) FROM event x WHERE x.run_id=bo.run_id)) AS t1,
         EXISTS (SELECT 1 FROM event d WHERE d.guid=bo.guid AND d.run_id=bo.run_id AND d.t>bo.t0
                 AND d.subsystem='Combat' AND d.feature='death' AND d.type='died') AS died
  FROM boards bo)
SELECT w.run_id AS run, r.build, w.name, datetime(w.t0/1000,'unixepoch','-8 hours') AS boarded_pst,
       (w.t1 - w.t0)/1000.0 AS ride_s, w.died,
       (SELECT COUNT(*) FROM event e WHERE e.guid=w.guid AND e.t>w.t0 AND e.t<=w.t1 AND e.subsystem='Combat'
          AND e.feature='retreat' AND e.type='start') AS retreat_starts,
       (SELECT COUNT(*) FROM event e WHERE e.guid=w.guid AND e.t>w.t0 AND e.t<=w.t1 AND e.subsystem='Guide'
          AND e.feature='interact' AND e.type='click' AND json_extract(e.payload,'$.entry')=44427) AS reclicks_44427,
       (SELECT COUNT(*) FROM event e WHERE e.guid=w.guid AND e.t>w.t0 AND e.t<=w.t1 AND e.subsystem='Guide'
          AND e.feature='quest' AND e.type='objective' AND json_extract(e.payload,'$.quest')=14212) AS credit_rows,
       (SELECT MAX(json_extract(e.payload,'$.to')) FROM event e WHERE e.guid=w.guid AND e.t>w.t0 AND e.t<=w.t1
          AND e.subsystem='Guide' AND e.feature='quest' AND e.type='objective' AND json_extract(e.payload,'$.quest')=14212) AS credit_to,
       (SELECT (MIN(e.t)-w.t0)/1000.0 FROM event e WHERE e.guid=w.guid AND e.t>w.t0 AND e.t<=w.t1 AND e.subsystem='Guide'
          AND e.feature='quest' AND e.type='objectives_done' AND json_extract(e.payload,'$.quest')=14212) AS done_at_s
FROM win w JOIN run r ON r.run_id=w.run_id ORDER BY w.t0;
