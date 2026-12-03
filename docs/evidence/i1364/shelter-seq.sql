-- :t0 is the run start in ms (sqlite3 -cmd ".parameter set :t0 N").
-- The tank's shelter sequence per party: each arrive and leave (shelter index/order, phase, result, why), then each
-- party's first Sentinel of Winter 244100 engage.
SELECT substr(b.name,2,1) AS party, e.t, e.type, json_extract(e.payload,'$.index') AS idx, json_extract(e.payload,'$.order') AS ord,
  json_extract(e.payload,'$.from_order') AS from_ord, json_extract(e.payload,'$.to_order') AS to_ord,
  json_extract(e.payload,'$.cycle') AS cycle, json_extract(e.payload,'$.phase') AS phase, json_extract(e.payload,'$.result') AS result, json_extract(e.payload,'$.why') AS why, json_extract(e.payload,'$.kind') AS kind,
  round(e.x,1) AS x, round(e.y,1) AS y
FROM event e JOIN bot b USING(guid)
WHERE e.t >= :t0 AND e.subsystem='Dungeon' AND e.feature='shelter' AND e.type IN ('arrive','leave') AND b.name LIKE 'Q_tank'
ORDER BY party, e.t;
SELECT substr(b.name,2,1) AS party, min(e.t) AS first_engage_244100
FROM event e JOIN bot b USING(guid)
WHERE e.t >= :t0 AND e.subsystem='Combat' AND e.feature='rotation' AND e.type='engage' AND json_extract(e.payload,'$.entry')=244100
GROUP BY party;
