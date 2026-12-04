-- run against the archived bots-events.sqlite: per window, the walk/stall/skip/fail counts for Puppal
SELECT CASE WHEN e.id BETWEEN 3165 AND 4717 THEN 'baseline' WHEN e.id > 12520 THEN 'fix' END AS win,
       e.subsystem||'.'||e.feature||'.'||e.type AS kind, count(*)
FROM event e JOIN bot b ON b.guid = e.guid
WHERE b.name = 'Puppal' AND (e.id BETWEEN 3165 AND 4717 OR e.id > 12520)
  AND e.type IN ('trip_open','hop_failed','failed','skip_unreachable','objective')
GROUP BY 1, 2;
