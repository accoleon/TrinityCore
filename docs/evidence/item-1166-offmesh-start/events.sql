-- Item 1166 curated event rows from the slice's bots-events.sqlite (runs 3 = Arm A at 9f399fe36333, 6 = Arm B at 25ff4f1debb2).
-- sqlite3 -readonly stacks/active/slice-i1166/logs/worldserver/bots-events.sqlite < events.sql
.mode list
.separator ' | '
SELECT 'run', run_id, build FROM run WHERE run_id IN (3, 6);
SELECT id, run_id, guid, subsystem || '.' || feature || '.' || type, round(x, 2), round(y, 2), round(z, 2), substr(payload, 1, 420)
FROM event
WHERE guid IN (12, 56) AND run_id IN (3, 6)
  AND (
       (subsystem = 'Travel' AND type IN ('fall', 'floor_exit', 'trip_close', 'walk_blocked', 'walk_escape'))
    OR (subsystem = 'Travel' AND feature = 'steer' AND type = 'blocked' AND id IN (1786, 1795))
    OR (subsystem = 'Travel' AND feature = 'steer' AND type = 'walk_reject' AND id IN (SELECT min(id) FROM event WHERE run_id = 3 AND type = 'walk_reject' GROUP BY guid))
    OR (subsystem = 'Travel' AND type = 'hop_done' AND run_id = 6 AND id IN (5186, 5278, 5574, 5758))
    OR (subsystem = 'Guide' AND feature = 'quest' AND type = 'accepted' AND payload LIKE '%"quest":65436%')
    OR (subsystem = 'Guide' AND feature = 'cursor' AND type = 'staged')
    OR (subsystem = 'Pool' AND feature IN ('park', 'logout'))
    OR (subsystem = 'Combat' AND feature = 'death')
  )
ORDER BY id;
