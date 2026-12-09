-- Run against stacks/active/i1385k/logs/worldserver/bots-events.sqlite (archived copy: see RAW-WINDOWS.md).
-- :t2 = 1796777977 (Auto Shot pass: Daelin Marksmanship on spawn 10001441/10001437, Kevyn Beast Mastery on a summoned 225983,
-- Wghunt Survival on spawn 10001498); :t3 = 1796778115 (Wild Thrash pass: Kevyn on the Cleave Training Dummy cluster).
.headers on
.mode column
SELECT '== Auto Shot starts (ranged_round_ms is the hasted ranged attack time)' AS q;
SELECT b.name, json_extract(e.payload,'$.target') AS target, json_extract(e.payload,'$.result') AS result, json_extract(e.payload,'$.queued') AS queued,
       json_extract(e.payload,'$.weapon_speed_ms') AS weapon_ms, json_extract(e.payload,'$.ranged_round_ms') AS round_ms,
       json_extract(e.payload,'$.weapon_min') AS wmin, json_extract(e.payload,'$.weapon_max') AS wmax, json_extract(e.payload,'$.ranged_ap') AS rap
FROM event e JOIN bot b ON b.guid=e.guid WHERE e.t > 1796777977*1000 AND e.t < 1796778115*1000 AND json_extract(e.payload,'$.what')='starts_auto_shot' ORDER BY e.t;
SELECT '== damage per spell, Auto Shot pass' AS q;
SELECT b.name, coalesce(json_extract(e.payload,'$.source'),'self') AS src, json_extract(e.payload,'$.spell') AS spell, count(*) AS hits,
       round(avg(json_extract(e.payload,'$.amount'))) AS avg_hit, sum(json_extract(e.payload,'$.amount')) AS total
FROM event e JOIN bot b ON b.guid=e.guid
WHERE e.t > 1796777977*1000 AND e.t < 1796778115*1000 AND e.feature='damage' AND e.type='done' AND b.name IN ('Daelin','Kevyn','Wghunt')
GROUP BY 1,2,3 ORDER BY 1,6 DESC;
SELECT '== Auto Shot hits: count, first-to-last span, mean interval on one target (ms), min/max hit' AS q;
SELECT b.name, count(*) AS hits, (max(e.t)-min(e.t))/1000.0 AS span_s, round((max(e.t)-min(e.t))*1.0/(count(*)-1)) AS mean_interval_ms,
       min(json_extract(e.payload,'$.amount')) AS min_hit, max(json_extract(e.payload,'$.amount')) AS max_hit
FROM event e JOIN bot b ON b.guid=e.guid
WHERE e.t > 1796777977*1000 AND e.t < 1796778115*1000 AND e.feature='damage' AND json_extract(e.payload,'$.spell')=75
GROUP BY b.name, json_extract(e.payload,'$.target_guid') ORDER BY 1;
SELECT '== Wild Thrash 1264355: hits per cast and amount per hit (both passes)' AS q;
SELECT (e.t/1000) - 1796777977 AS t_s, count(*) AS targets, min(json_extract(e.payload,'$.amount')) AS min_hit, max(json_extract(e.payload,'$.amount')) AS max_hit,
       group_concat(DISTINCT json_extract(e.payload,'$.target')) AS targets_hit
FROM event e JOIN bot b ON b.guid=e.guid
WHERE e.t > 1796777977*1000 AND b.name='Kevyn' AND json_extract(e.payload,'$.spell')=1264355 GROUP BY e.t ORDER BY e.t;
