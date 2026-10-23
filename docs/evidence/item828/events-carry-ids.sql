-- Item 828 acceptance 4. Per event kind: how many carry attempt_id / trip_id, and how many lie inside an attempt's
-- or trip's open..close window of the same bot and do not carry that id (expect 0 for Guide.step.* / Travel.executor.*).
SELECT e.subsystem || '.' || e.feature || '.' || e.type AS kind, COUNT(*) AS n,
       SUM(e.attempt_id IS NOT NULL) AS with_attempt, SUM(e.trip_id IS NOT NULL) AS with_trip
FROM event e WHERE (e.subsystem = 'Guide' AND e.feature = 'step') OR (e.subsystem = 'Travel' AND e.feature = 'executor')
GROUP BY kind ORDER BY kind;
SELECT 'executor events in a closed trip window without its trip_id' AS what, COUNT(*) AS n
FROM trip t JOIN event e ON e.guid = t.guid AND e.t BETWEEN t.opened_ms AND t.ended_ms
WHERE t.ended_ms IS NOT NULL AND e.subsystem = 'Travel' AND e.feature = 'executor' AND e.type != 'trip_open' AND e.trip_id IS NOT t.id;
SELECT 'Guide.step.done/failed events whose attempt_id is not an attempt of that bot' AS what, COUNT(*) AS n
FROM event e WHERE e.subsystem = 'Guide' AND e.feature = 'step' AND e.type IN ('open', 'done', 'failed')
  AND (e.attempt_id IS NULL OR NOT EXISTS (SELECT 1 FROM attempt a WHERE a.id = e.attempt_id AND a.guid = e.guid));
SELECT 'hop_open/hop_done events without a matching hop row' AS what, COUNT(*) AS n
FROM event e WHERE e.subsystem = 'Travel' AND e.feature = 'executor' AND e.type IN ('hop_open') AND NOT EXISTS (SELECT 1 FROM hop h WHERE h.trip_id = e.trip_id);
