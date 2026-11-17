-- Item 1068 acceptance queries over a bots-events.sqlite copy (Fanley = guid 10).
-- Usage: sqlite3 -readonly <file> -cmd ".parameter set :since <ms>" -cmd ".parameter set :until <ms>" < acceptance.sql
.headers on
.mode list
-- (c) engage->yield flips per creature guid; `reengaged` = the same guid picked again after the yield (the cycle).
WITH d AS (SELECT t, id, json_extract(payload,'$.verb') v, json_extract(payload,'$.guid') g,
  LEAD(json_extract(payload,'$.verb')) OVER (ORDER BY t, id) nv, LEAD(t) OVER (ORDER BY t, id) nt
  FROM event WHERE guid=10 AND feature='target' AND type='decision' AND t >= :since AND t < :until)
SELECT 'flips' AS q, g, COUNT(*) AS engage_to_yield,
  SUM(EXISTS(SELECT 1 FROM event e WHERE e.guid=10 AND e.type='decision' AND e.t > d.nt AND e.t < :until
             AND json_extract(e.payload,'$.guid')=d.g)) AS reengaged
FROM d WHERE v='engage' AND nv='yield' GROUP BY g;
-- rotation engages and fight ends per creature guid
SELECT 'rotation_engage' AS q, json_extract(payload,'$.guid') g, COUNT(*) n FROM event
WHERE guid=10 AND feature='rotation' AND type='engage' AND t >= :since AND t < :until GROUP BY g;
SELECT 'fight_end' AS q, t, round(x,1) x, round(y,1) y, json_extract(payload,'$.result') result, json_extract(payload,'$.kills') kills
FROM event WHERE guid=10 AND feature='rotation' AND type='fight_end' AND t >= :since AND t < :until ORDER BY t;
-- (b) trip outcomes; (a) quest objectives and step 135 (zygor_step 62)
SELECT 'trip_close' AS q, t, json_extract(payload,'$.trip_no') trip, json_extract(payload,'$.outcome') outcome
FROM event WHERE guid=10 AND type='trip_close' AND t >= :since AND t < :until ORDER BY t;
SELECT 'quest' AS q, t, type, substr(payload,1,160) FROM event WHERE guid=10 AND t >= :since AND t < :until
AND ((feature='quest' AND type='objective' AND json_extract(payload,'$.quest') IN (26295,26296))
     OR (feature='step' AND json_extract(payload,'$.step')=135)) ORDER BY t;
-- give-up and cost
SELECT 'unreachable' AS q, t, payload FROM event WHERE guid=10 AND type='unreachable' AND t >= :since AND t < :until;
SELECT 'walk_cost' AS q, t, payload FROM event WHERE guid=10 AND type='walk_cost' AND t >= :since AND t < :until ORDER BY t;
