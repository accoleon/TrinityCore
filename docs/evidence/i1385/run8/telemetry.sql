-- sqlite3 -readonly stacks/active/i1385f/logs/worldserver/bots-events.sqlite < telemetry.sql, with :boot_ms / :end_ms the attempt's boot window (ms)
-- Information: floor_exit drops on map 3004 by place and height; deaths on map 3004 by bot, source and spell.
.headers on
.mode list
.parameter set :boot_ms 0
.parameter set :end_ms 9999999999999
SELECT 'floor_exit_drop' AS check_name, round(e.x/10)*10 AS x10, round(e.y/10)*10 AS y10, round(e.z) AS z_from,
       round(json_extract(e.payload,'$.drop'),1) AS drop_yd, COUNT(*) AS n FROM event e
 WHERE e.subsystem='Travel' AND e.feature='steer' AND e.type='floor_exit' AND e.map=3004 AND e.t >= :boot_ms AND e.t < :end_ms
   AND json_extract(e.payload,'$.result')='drop' GROUP BY 2,3,4,5 ORDER BY n DESC;
SELECT 'deaths' AS check_name, b.name, json_extract(e.payload,'$.source') AS source, json_extract(e.payload,'$.spell') AS spell,
       json_extract(e.payload,'$.overkill') AS overkill, datetime(e.t/1000,'unixepoch') AS at, round(e.x,1) AS x, round(e.y,1) AS y FROM event e JOIN bot b ON b.guid=e.guid
 WHERE e.subsystem='Combat' AND e.feature='damage' AND e.type='taken' AND e.map=3004 AND e.t >= :boot_ms AND e.t < :end_ms
   AND json_extract(e.payload,'$.killed') = 1 ORDER BY e.t;
SELECT 'deaths_by_spell' AS check_name, json_extract(e.payload,'$.spell') AS spell, json_extract(e.payload,'$.source') AS source, COUNT(*) AS deaths FROM event e
 WHERE e.subsystem='Combat' AND e.feature='damage' AND e.type='taken' AND e.map=3004 AND e.t >= :boot_ms AND e.t < :end_ms
   AND json_extract(e.payload,'$.killed') = 1 GROUP BY 2,3 ORDER BY 4 DESC;
