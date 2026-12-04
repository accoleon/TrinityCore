SELECT e.id, e.subsystem, e.feature, e.type, substr(e.payload, 1, 300)
FROM event e JOIN bot b ON b.guid = e.guid
WHERE b.name = 'Whelppal' AND e.subsystem = 'Guide' AND e.type IN ('click', 'objective', 'skip_unreachable', 'hold', 'done')
ORDER BY e.id;
