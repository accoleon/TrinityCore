-- Illusa's rotation in one window (:t0..:t1 ms, the bot events database): casts by kind, idles, fight ends, and the
-- Spectral Illusion 250373 summons are counted in Server.log (Triggering spell 1250385).
SELECT json_extract(e.payload,'$.what') AS what, count(*) FROM event e JOIN bot b ON b.guid=e.guid
WHERE b.name='Illusa' AND e.feature='rotation' AND e.type='cast' AND e.t BETWEEN :t0 AND :t1 GROUP BY 1;
SELECT e.type, json_extract(e.payload,'$.result') AS result, json_extract(e.payload,'$.why') AS why, count(*) FROM event e JOIN bot b ON b.guid=e.guid
WHERE b.name='Illusa' AND e.feature='rotation' AND e.type IN ('fight_end','idle','engage') AND e.t BETWEEN :t0 AND :t1 GROUP BY 1,2,3;
