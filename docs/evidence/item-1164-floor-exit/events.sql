-- sqlite3 -readonly stacks/active/slice-i1164/logs/worldserver/bots-events.sqlite < events.sql
-- Key events of the acceptance runs on build d19ba5eb73bd (run 14) and Kevyn's own exit on 09ef9f66aa7d+ (run 13).
.mode tabs
SELECT e.id, e.run_id, b.name, round(e.x,2), round(e.y,2), round(e.z,2), e.feature || '.' || e.type,
       substr(e.payload, 1, 300)
FROM event e JOIN bot b ON b.guid = e.guid
WHERE (e.run_id = 14 AND b.name IN ('Halsey', 'Fanley')
       AND (e.type IN ('floor_exit', 'gossip', 'objective', 'parked', 'walk_escape')
            OR (e.type = 'trip_close' AND e.payload NOT LIKE '%"cleared"%')
            OR (e.type = 'leg' AND e.payload LIKE '%"how":"fly"%')))
   OR (e.run_id = 13 AND b.name = 'Kevyn' AND e.type = 'floor_exit')
   OR (e.run_id IN (3, 5) AND b.name = 'Kevyn' AND e.type = 'trip_close' AND e.payload LIKE '%hop_failed%')
ORDER BY e.id;
SELECT 'run14_failures', b.name, count(*) FROM event e JOIN bot b ON b.guid = e.guid
WHERE e.run_id = 14 AND b.name IN ('Halsey', 'Fanley')
  AND (e.payload LIKE '%hop_failed%' OR e.payload LIKE '%route_stopped%' OR e.type = 'parked') GROUP BY b.name;
