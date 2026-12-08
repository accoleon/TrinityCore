-- sqlite3 -readonly -cmd ".parameter init" stacks/active/i1385b/logs/worldserver/bots-events.sqlite < telemetry.sql, with :boot_ms / :end_ms the attempt's boot window (ms)
-- The run-3 acceptance's telemetry half: no floor_exit drop on map 3004, and the steer legs toward Vexhul's anchor
-- (712.96, -8.56, 464.55) by path type (132 = INCOMPLETE | FARFROMPOLY_END was run 2's).
.headers on
.mode list
.parameter set :boot_ms 0
.parameter set :end_ms 9999999999999
SELECT 'floor_exit_drop' AS check_name, COUNT(*) AS n FROM event e
 WHERE e.subsystem='Travel' AND e.feature='steer' AND e.type='floor_exit' AND e.map=3004 AND e.t >= :boot_ms AND e.t < :end_ms
   AND json_extract(e.payload,'$.result')='drop';
SELECT 'leg_to_vexhul' AS check_name, json_extract(e.payload,'$.path_type') AS path_type, json_extract(e.payload,'$.leg_cause') AS leg_cause,
       COUNT(*) AS legs, COUNT(DISTINCT e.guid) AS bots FROM event e
 WHERE e.subsystem='Travel' AND e.feature='steer' AND e.type='leg' AND e.map=3004 AND e.t >= :boot_ms AND e.t < :end_ms
   AND abs(json_extract(e.payload,'$.dst_x') - 712.96) < 0.1 AND abs(json_extract(e.payload,'$.dst_y') + 8.56) < 0.1
 GROUP BY 2, 3 ORDER BY legs DESC;
SELECT 'fall_landed' AS check_name, json_extract(e.payload,'$.on') AS on_what, COUNT(*) AS n, MIN(round(e.z,1)) AS min_z FROM event e
 WHERE e.subsystem='Travel' AND e.feature='fall' AND e.type='landed' AND e.map=3004 AND e.t >= :boot_ms AND e.t < :end_ms AND e.x > 530 GROUP BY 2;
SELECT 'deaths' AS check_name, b.name, json_extract(e.payload,'$.source') AS source, json_extract(e.payload,'$.spell') AS spell,
       json_extract(e.payload,'$.overkill') AS overkill, datetime(e.t/1000,'unixepoch') AS at FROM event e JOIN bot b ON b.guid=e.guid
 WHERE e.subsystem='Combat' AND e.feature='damage' AND e.type='taken' AND e.map=3004 AND e.t >= :boot_ms AND e.t < :end_ms
   AND json_extract(e.payload,'$.killed') = 1 ORDER BY e.t;
SELECT 'environmental' AS check_name, b.name, json_extract(e.payload,'$.env_type') AS env_type, COUNT(*) AS ticks, SUM(json_extract(e.payload,'$.damage')) AS damage
  FROM event e JOIN bot b ON b.guid=e.guid WHERE e.subsystem='Combat' AND e.feature='death' AND e.type='environmental' AND e.map=3004 AND e.t >= :boot_ms AND e.t < :end_ms GROUP BY 2,3;
