SELECT e.id, strftime('%Y-%m-%d %H:%M:%f', t/1000.0, 'unixepoch') utc, b.name, e.subsystem||'.'||e.feature||'.'||e.type kind, e.map, round(e.z, 1) z, payload
FROM event e LEFT JOIN bot b ON b.guid = e.guid
WHERE e.t >= (strftime('%s', '2026-11-16 22:25:00') * 1000)
  AND ((e.subsystem = 'Group' AND e.feature = 'finder' AND e.type IN ('teleport', 'stale'))
    OR (e.subsystem = 'Travel' AND e.feature = 'fall')
    OR (e.subsystem = 'Travel' AND e.feature = 'steer' AND e.type = 'fall' AND b.name = 'Kevyn'))
ORDER BY e.id;
