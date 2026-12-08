-- sqlite3 -readonly stacks/active/i1385c/logs/worldserver/bots-events.sqlite < damage.sql, :boot_ms / :end_ms set to the attempt's window (ms)
-- Per-bot boss damage on Nek'zali (259927) and on The Twin Fangs (257361, 257368) from the bots' Combat.damage.done rows
-- (pets and totems are credited to their owner; the row's source names them), the fight window being the first to the last
-- boss hit; then the per-spell split for Agdem and two other damage dealers.
.headers on
.mode list
.parameter set :boot_ms 0
.parameter set :end_ms 9999999999999
CREATE TEMP TABLE hit AS SELECT e.t, b.name, CAST(json_extract(e.payload,'$.target_entry') AS INT) AS entry,
  json_extract(e.payload,'$.spell') AS spell, COALESCE(json_extract(e.payload,'$.source'), b.name) AS source,
  json_extract(e.payload,'$.amount') AS amount FROM event e JOIN bot b ON b.guid=e.guid
  WHERE e.subsystem='Combat' AND e.feature='damage' AND e.type='done' AND e.map=3004 AND e.t >= :boot_ms AND e.t < :end_ms;
CREATE TEMP TABLE fight AS SELECT CASE WHEN entry=259927 THEN 'Nekzali' ELSE 'TwinFangs' END AS boss, MIN(t) AS t0, MAX(t) AS t1
  FROM hit WHERE entry IN (259927,257361,257368) GROUP BY 1;
SELECT f.boss, ROUND((f.t1-f.t0)/1000.0,1) AS window_s, h.name, ROUND(SUM(h.amount)/1e6,2) AS dmg_M,
  ROUND(SUM(h.amount)/((f.t1-f.t0)/1000.0)/1000,1) AS dps_k,
  ROUND(100.0*SUM(h.amount)/(SELECT SUM(amount) FROM hit h2 WHERE (CASE WHEN h2.entry=259927 THEN 'Nekzali' ELSE 'TwinFangs' END)=f.boss AND h2.entry IN (259927,257361,257368)),1) AS share_pct
  FROM hit h JOIN fight f ON (CASE WHEN h.entry=259927 THEN 'Nekzali' ELSE 'TwinFangs' END)=f.boss
  WHERE h.entry IN (259927,257361,257368) GROUP BY f.boss, h.name ORDER BY f.boss, dmg_M DESC;
SELECT h.name, h.source, h.spell, COUNT(*) AS hits, ROUND(SUM(h.amount)/1e6,2) AS dmg_M, MAX(h.amount) AS max_hit
  FROM hit h WHERE h.entry=259927 AND h.name IN ('Agdem','Wgmage','Kevyn','Gunnar','Raiford','Jairund') GROUP BY 1,2,3 HAVING dmg_M >= 0.1 ORDER BY 1, dmg_M DESC;
-- Expurgation (383346) per Retribution bot on both bosses: hits, total and largest tick (the tick-growth check).
SELECT h.name, CASE WHEN h.entry=259927 THEN 'Nekzali' ELSE 'TwinFangs' END AS boss, COUNT(*) AS hits, ROUND(SUM(h.amount)/1e6,2) AS dmg_M, MAX(h.amount) AS max_tick
  FROM hit h WHERE h.spell=383346 AND h.entry IN (259927,257361,257368) GROUP BY 1,2 ORDER BY 2,1;
-- Deaths on map 3004 by spell.
SELECT json_extract(e.payload,'$.spell') AS spell, json_extract(e.payload,'$.source') AS source, COUNT(*) AS deaths FROM event e
 WHERE e.subsystem='Combat' AND e.feature='damage' AND e.type='taken' AND e.map=3004 AND e.t >= :boot_ms AND e.t < :end_ms
   AND json_extract(e.payload,'$.killed') = 1 GROUP BY 1,2 ORDER BY 3 DESC;
