-- :t0/:t1 window: every non-tomb kill by a party (the Avatar of Determination 241869 kill ends its fight), to set
-- against tomb-apps' application ends.
SELECT substr(b.name,2,1) AS party, e.t, json_extract(e.payload,'$.target') AS killed
FROM event e JOIN bot b USING(guid)
WHERE e.t BETWEEN :t0 AND :t1 AND json_extract(e.payload,'$.killed')=1 AND json_extract(e.payload,'$.target_entry')!=246591
ORDER BY 1, 2;
