SELECT e.id, e.t, e.type, json_extract(payload,'$.quest') AS quest, COALESCE(json_extract(payload,'$.from'),'') AS "from",
       COALESCE(json_extract(payload,'$.to'),'') AS "to", COALESCE(json_extract(payload,'$.required'),'') AS required
FROM event e JOIN bot b USING (guid)
WHERE b.name='Qevthree' AND e.subsystem='Guide' AND e.feature='quest' AND e.type IN ('objective','objectives_done')
  AND json_extract(payload,'$.quest') IN (47,60) ORDER BY e.t, e.id;
