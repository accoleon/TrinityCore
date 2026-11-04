-- item 914 regression windows: steer outcomes per bot between two event times (ms).
-- sqlite3 -readonly 'file:stacks/active/slice-i914w/logs/worldserver/bots-events.sqlite?mode=ro' \
--   -cmd '.parameter set @t0 <start_ms>' -cmd '.parameter set @t1 <end_ms>' < windows.sql
SELECT b.name,
       SUM(e.type = 'leg')          AS legs,
       SUM(e.type = 'blocked')      AS blocked,
       SUM(e.type = 'walk_reject')  AS walk_reject_events,
       SUM(e.type = 'walk_escape')  AS walk_escape,
       SUM(e.type = 'leg' AND json_extract(e.payload, '$.walk') NOT IN ('ok', 'skip')) AS legs_with_would_reject
FROM event e JOIN bot b ON b.guid = e.guid
WHERE e.feature = 'steer' AND e.t BETWEEN @t0 AND @t1
GROUP BY b.name ORDER BY b.name;
SELECT 'route_stops', COUNT(*) FROM event WHERE feature = 'executor' AND type = 'trip_close'
  AND json_extract(payload, '$.outcome') = 'hop_failed' AND t BETWEEN @t0 AND @t1;
