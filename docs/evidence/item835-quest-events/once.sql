SELECT json_extract(payload,'$.quest') AS quest, COUNT(*) AS n FROM event e JOIN bot b USING(guid) WHERE b.name='Qevthree' AND e.feature='quest' AND e.type='objectives_done' GROUP BY 1;
