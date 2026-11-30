-- Item 1015: rider seat/eject (Guide.step.watch vehicle field), deaths, credit rows. Run: sqlite3 -readonly -header bots-events.sqlite < ride-windows.sql
SELECT e.t/1000.0 AS t_s, b.name, e.feature||'.'||e.type AS ev, json_extract(e.payload,'$.vehicle') AS vehicle, json_extract(e.payload,'$.step') AS step, json_extract(e.payload,'$.alive') AS alive
FROM event e JOIN bot b ON b.guid=e.guid WHERE b.name IN ('Bswar','Bsmag') AND e.run_id=(SELECT max(run_id) FROM run)
 AND ((e.feature='step' AND e.type='watch') OR e.feature='death') ORDER BY e.t;
SELECT b.name, count(*) AS credit_rows, max(json_extract(e.payload,'$.to')) AS credit_to FROM event e JOIN bot b ON b.guid=e.guid
 WHERE e.run_id=(SELECT max(run_id) FROM run) AND e.feature='quest' AND e.type='objective' AND json_extract(e.payload,'$.quest')=14212 GROUP BY 1;
