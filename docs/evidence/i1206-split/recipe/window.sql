-- 5-minute window from each run's start: reference run 3 (unsplit 939b533372) vs run 6 (split a36d558218)
.headers on
.mode column
WITH w AS (SELECT e.run_id, e.subsystem || '.' || e.feature || '.' || e.type AS ev, e.guid
           FROM event e JOIN run r USING (run_id)
           WHERE e.run_id IN (3, 6) AND e.t >= r.started_ms AND e.t < r.started_ms + 300000)
SELECT ev,
       SUM(run_id = 3) AS ref_run3, SUM(run_id = 6) AS split_run6
FROM w
WHERE ev GLOB 'Guide.step.*' OR ev GLOB 'Guide.quest.*' OR ev GLOB 'Guide.interact.*' OR ev GLOB 'Guide.cursor.*'
   OR ev GLOB 'Combat.rotation.*' OR ev GLOB 'Pool.login.attached' OR ev GLOB 'Pool.logout.*' OR ev GLOB 'Travel.executor.trip_*'
GROUP BY ev ORDER BY ev;
SELECT run_id, COUNT(DISTINCT guid) AS bots_with_events, COUNT(*) AS events
FROM event e JOIN run r USING (run_id)
WHERE e.run_id IN (3, 6) AND e.t >= r.started_ms AND e.t < r.started_ms + 300000 AND guid IS NOT NULL GROUP BY run_id;
