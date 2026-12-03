-- :t0 is the run start in ms (sqlite3 -cmd ".parameter set :t0 N").
-- Every assist pick of a Glacial Tomb 246591 with its reason, and whether the bot was in combat (the prison step's
-- reason is "it holds party member ..."), per party.
SELECT substr(b.name,2,1) AS party, b.name, e.t, json_extract(e.payload,'$.aided') AS aided, json_extract(e.payload,'$.reason') AS reason
FROM event e JOIN bot b USING(guid)
WHERE e.t >= :t0 AND e.subsystem='Combat' AND e.feature='target' AND e.type='assist' AND json_extract(e.payload,'$.what')='attack'
  AND json_extract(e.payload,'$.entry')=246591
ORDER BY e.t;
