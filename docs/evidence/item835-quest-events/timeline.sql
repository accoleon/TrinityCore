SELECT e.id, strftime('%H:%M:%f', e.t/1000.0, 'unixepoch') AS utc, e.subsystem||'.'||e.feature||'.'||e.type AS ev,
       json_extract(payload,'$.step') AS step, json_extract(payload,'$.quest') AS quest,
       COALESCE(json_extract(payload,'$.entry'), '') AS entry,
       COALESCE(json_extract(payload,'$.from'),'') AS "from", COALESCE(json_extract(payload,'$.to'),'') AS "to",
       COALESCE(json_extract(payload,'$.required'),'') AS required, COALESCE(json_extract(payload,'$.xp'),'') AS xp,
       COALESCE(json_extract(payload,'$.reward_item'),json_extract(payload,'$.item'),'') AS item,
       COALESCE(json_extract(payload,'$.result'),'') AS result, COALESCE(json_extract(payload,'$.action'),'') AS action
FROM event e JOIN bot b USING (guid)
WHERE b.name='Qevtest' AND e.subsystem='Guide' AND e.feature IN ('step','quest','interact') AND e.type NOT IN ('open','done') OR (b.name='Qevtest' AND e.subsystem='Guide' AND e.feature='step' AND e.type IN ('open','done') AND 0)
ORDER BY e.t, e.id;
