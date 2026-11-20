-- Item 1078: spot picks (Combat.spacing.posture what=dps_spot / healer_spot / *_none) per class in Shadowfang Keep (map 33),
-- with the average walk, and every pick whose reason is not lost_sight / out_of_range.
-- Usage: sqlite3 -readonly <bots-events.sqlite> -cmd "CREATE TEMP TABLE sel(run_id INTEGER, map INTEGER); INSERT INTO sel VALUES (<run_id>, 33);" < spots.sql
.headers on
.mode column
SELECT '== picks per class (map)' AS section;
SELECT CASE b.class WHEN 1 THEN 'warrior' WHEN 3 THEN 'hunter' WHEN 4 THEN 'rogue' WHEN 5 THEN 'priest' WHEN 8 THEN 'mage' END cls,
       COUNT(DISTINCT e.guid) bots,
       SUM(json_extract(e.payload,'$.what') IN ('dps_spot','healer_spot')) picks,
       SUM(json_extract(e.payload,'$.what') IN ('dps_spot_none','healer_spot_none')) none_rows,
       ROUND(AVG(CASE WHEN json_extract(e.payload,'$.what') IN ('dps_spot','healer_spot') THEN json_extract(e.payload,'$.walk_yd') END),1) avg_walk_yd,
       SUM(json_extract(e.payload,'$.fallback') = 1) fallback,
       SUM(json_extract(e.payload,'$.resting_rejected')) resting_rejected_points,
       SUM(json_extract(e.payload,'$.resting_walk_rejected')) resting_rejected_walks
FROM event e JOIN sel s ON s.run_id = e.run_id AND s.map = e.map JOIN bot b ON b.guid = e.guid
WHERE e.subsystem='Combat' AND e.feature='spacing' AND e.type='posture'
  AND json_extract(e.payload,'$.what') IN ('dps_spot','healer_spot','dps_spot_none','healer_spot_none')
GROUP BY 1 ORDER BY 1;
SELECT '== picks by class, reason, lost' AS section;
SELECT CASE b.class WHEN 1 THEN 'warrior' WHEN 3 THEN 'hunter' WHEN 4 THEN 'rogue' WHEN 5 THEN 'priest' WHEN 8 THEN 'mage' END cls,
       json_extract(e.payload,'$.what') what, json_extract(e.payload,'$.reason') reason, json_extract(e.payload,'$.lost') lost,
       COUNT(*) n, ROUND(AVG(json_extract(e.payload,'$.walk_yd')),1) avg_walk_yd
FROM event e JOIN sel s ON s.run_id = e.run_id AND s.map = e.map JOIN bot b ON b.guid = e.guid
WHERE e.subsystem='Combat' AND e.feature='spacing' AND e.type='posture'
  AND json_extract(e.payload,'$.what') IN ('dps_spot','healer_spot','dps_spot_none','healer_spot_none')
GROUP BY 1,2,3,4 ORDER BY 1,2,3,4;
SELECT '== every pick whose reason is not lost_sight / out_of_range' AS section;
SELECT e.t, e.guid, json_extract(e.payload,'$.what') what, json_extract(e.payload,'$.posture') posture, json_extract(e.payload,'$.reason') reason
FROM event e JOIN sel s ON s.run_id = e.run_id AND s.map = e.map
WHERE e.subsystem='Combat' AND e.feature='spacing' AND e.type='posture'
  AND json_extract(e.payload,'$.what') IN ('dps_spot','healer_spot','dps_spot_none','healer_spot_none')
  AND COALESCE(json_extract(e.payload,'$.reason'),'') NOT IN ('lost_sight','out_of_range');
SELECT '== count of those rows' AS section;
SELECT COUNT(*) n FROM event e JOIN sel s ON s.run_id = e.run_id AND s.map = e.map
WHERE e.subsystem='Combat' AND e.feature='spacing' AND e.type='posture'
  AND json_extract(e.payload,'$.what') IN ('dps_spot','healer_spot','dps_spot_none','healer_spot_none')
  AND COALESCE(json_extract(e.payload,'$.reason'),'') NOT IN ('lost_sight','out_of_range');
SELECT '== furthest boss killed per party (boss kill order of the run)' AS section;
SELECT json_extract(payload,'$.group') g, json_extract(payload,'$.name') boss, MAX(json_extract(payload,'$.kill_n')) kill_n,
       time(t/1000,'unixepoch') utc
FROM event e JOIN sel s ON s.run_id = e.run_id AND s.map = e.map
WHERE e.subsystem='Group' AND e.feature='pull' AND e.type='kill'
  AND json_extract(payload,'$.name') IN ('Rethilgore','Baron Ashbury','Baron Silverlaine','Commander Springvale','Lord Walden','Lord Godfrey',
      'Randolph Moloch','Lord Overheat','Hogger')
GROUP BY 1,2 ORDER BY 1, t;
