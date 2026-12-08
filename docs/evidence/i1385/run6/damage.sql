-- sqlite3 -readonly stacks/active/i1385e/logs/worldserver/bots-events.sqlite < damage.sql, :boot_ms / :end_ms set to the attempt's window (ms)
-- Per-bot boss damage on The Lost Explorers (First Mate Nama 261835, Scrollsage Iku 261843, Trader Gebbo 261848) and on Sszorak (257347)
-- from the bots' Combat.damage.done rows (pets and totems are credited to their owner), the fight window being the first
-- to the last boss hit; then the damage on each add entry of the two fights.
.headers on
.mode list
.parameter set :boot_ms 0
.parameter set :end_ms 9999999999999
CREATE TEMP TABLE hit AS SELECT e.t, b.name, CAST(json_extract(e.payload,'$.target_entry') AS INT) AS entry,
  json_extract(e.payload,'$.spell') AS spell, COALESCE(json_extract(e.payload,'$.source'), b.name) AS source,
  json_extract(e.payload,'$.amount') AS amount FROM event e JOIN bot b ON b.guid=e.guid
  WHERE e.subsystem='Combat' AND e.feature='damage' AND e.type='done' AND e.map=3004 AND e.t >= :boot_ms AND e.t < :end_ms;
CREATE TEMP TABLE bh AS SELECT *, CASE WHEN entry IN (261835,261843,261848) THEN 'Explorers' ELSE 'Sszorak' END AS boss FROM hit WHERE entry IN (261835,261843,261848,257347);
CREATE TEMP TABLE fight AS SELECT boss, MIN(t) AS t0, MAX(t) AS t1 FROM bh GROUP BY 1;
SELECT f.boss, ROUND((f.t1-f.t0)/1000.0,1) AS window_s, h.name, ROUND(SUM(h.amount)/1e6,2) AS dmg_M,
  ROUND(SUM(h.amount)/((f.t1-f.t0)/1000.0)/1000,1) AS dps_k,
  ROUND(100.0*SUM(h.amount)/(SELECT SUM(amount) FROM bh h2 WHERE h2.boss=f.boss),1) AS share_pct
  FROM bh h JOIN fight f ON h.boss=f.boss GROUP BY f.boss, h.name ORDER BY f.boss, dmg_M DESC;
SELECT 'per_boss_entry' AS what, entry, ROUND(SUM(amount)/1e6,2) AS dmg_M FROM bh GROUP BY entry;
SELECT 'adds' AS what, h.entry, COUNT(DISTINCT h.name) AS bots, ROUND(SUM(h.amount)/1e6,2) AS dmg_M FROM hit h, fight f
 WHERE h.t BETWEEN f.t0 AND f.t1 AND h.entry NOT IN (261835,261843,261848,257347) GROUP BY h.entry ORDER BY dmg_M DESC;
