-- Run 11 per-defect reads over a boot's bots-events.sqlite (sqlite3 -readonly <db> < defects.sql).
.headers on
.mode list
SELECT '== pulls: healer mana floor at each pull' AS section;
SELECT t, json_extract(payload,'$.pull_n') AS pull_n, json_extract(payload,'$.picker') AS picker, json_extract(payload,'$.name') AS target,
       ROUND(json_extract(payload,'$.healer_mana_min'),1) AS healer_mana_min, json_extract(payload,'$.healer_mana_min_name') AS lowest_healer
  FROM event WHERE feature='pull' AND type='pull' AND json_extract(payload,'$.result')='pulling' ORDER BY t;
SELECT '== healer ready holds' AS section;
SELECT t, json_extract(payload,'$.result') AS result, json_extract(payload,'$.pull_n') AS pull_n, json_extract(payload,'$.seconds') AS seconds,
       json_extract(payload,'$.waiting') AS waiting FROM event WHERE feature='pull' AND type='healer_hold' ORDER BY t;
SELECT '== Refreshment Table / Soulwell' AS section;
SELECT json_extract(payload,'$.result') AS result, json_extract(payload,'$.item') AS item, COUNT(*) AS n, SUM(json_extract(payload,'$.count')) AS items
  FROM event WHERE feature='run' AND type='conjure' GROUP BY 1,2;
SELECT '== drink: used / empty per healer seat (any time this boot)' AS section;
SELECT b.name, e.type, json_extract(payload,'$.why') AS why, json_extract(payload,'$.item') AS item, COUNT(*) AS n
  FROM event e JOIN bot b ON b.guid=e.guid WHERE e.subsystem='Items' AND json_extract(payload,'$.category')='drink' GROUP BY 1,2,3,4;
SELECT '== encounters' AS section;
SELECT id, name, result, (ended_ms-opened_ms)/1000.0 AS seconds FROM encounter ORDER BY id;
SELECT '== Dispatch 2098 (Raiford, Outlaw): verified casts and refusals by result' AS section;
SELECT b.name, e.type, COALESCE(json_extract(payload,'$.result'),'') AS result, COUNT(*) AS n
  FROM event e JOIN bot b ON b.guid=e.guid WHERE e.type IN ('cast_verified','cast_refused') AND CAST(json_extract(payload,'$.spell') AS INTEGER)=2098 GROUP BY 1,2,3;
SELECT '== Devastation spells (Kozal): verified casts' AS section;
SELECT b.name, json_extract(payload,'$.spell') AS spell, COUNT(*) AS n FROM event e JOIN bot b ON b.guid=e.guid
 WHERE e.type='cast_verified' AND CAST(json_extract(payload,'$.spell') AS INTEGER) IN (359073,382411,375087,370553,357211) GROUP BY 1,2;
SELECT '== Efflorescence 145205: verified casts and the gap between them' AS section;
SELECT b.name, COUNT(*) AS casts, ROUND(MIN(gap)/1000.0,1) AS min_gap_s, ROUND(AVG(gap)/1000.0,1) AS avg_gap_s FROM (
  SELECT e.guid, e.t - LAG(e.t) OVER (PARTITION BY e.guid ORDER BY e.t) AS gap FROM event e
   WHERE e.type IN ('cast_verified','cast_unverified') AND CAST(json_extract(payload,'$.spell') AS INTEGER)=145205) x JOIN bot b ON b.guid=x.guid GROUP BY 1;
SELECT '== Surging Totem 444995 / Healing Rain casts' AS section;
SELECT b.name, json_extract(payload,'$.spell') AS spell, e.type, COUNT(*) AS n FROM event e JOIN bot b ON b.guid=e.guid
 WHERE e.type IN ('cast_verified','cast_unverified','cast_refused') AND CAST(json_extract(payload,'$.spell') AS INTEGER) IN (444995,73920) GROUP BY 1,2,3;
SELECT '== Fury (Hrwarr): Rampage / Bloodthirst / Raging Blow casts per encounter and the share of the fight inside 4 s after a Rampage (Enrage 184362 lower bound)' AS section;
WITH enc AS (SELECT id, opened_ms, ended_ms FROM encounter),
r AS (SELECT e.t, CAST(json_extract(payload,'$.spell') AS INTEGER) AS spell FROM event e JOIN bot b ON b.guid=e.guid
      WHERE b.name='Hrwarr' AND e.type IN ('cast_verified','cast_unverified'))
SELECT enc.id,
  SUM(r.spell=184367) AS rampage, SUM(r.spell=23881) AS bloodthirst, SUM(r.spell=85288) AS raging_blow,
  ROUND(100.0 * (SELECT SUM(MIN(4000, COALESCE(nx - t, 4000))) FROM (SELECT r2.t, LEAD(r2.t) OVER (ORDER BY r2.t) AS nx FROM r r2
      WHERE r2.spell=184367 AND r2.t BETWEEN enc.opened_ms AND enc.ended_ms)) / (enc.ended_ms - enc.opened_ms), 1) AS rampage_cover_pct
FROM enc LEFT JOIN r ON r.t BETWEEN enc.opened_ms AND enc.ended_ms GROUP BY enc.id;
