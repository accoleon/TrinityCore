-- Cast refusals of the caster bots inside each pull (bots-events.sqlite, run 13).
SELECT e2.id AS pull, b.name, json_extract(e.payload,'$.spell') AS spell, json_extract(e.payload,'$.result') AS result, COUNT(*) AS n
  FROM event e JOIN bot b ON b.guid = e.guid JOIN encounter e2 ON e.t BETWEEN e2.opened_ms AND e2.ended_ms
 WHERE e.type = 'cast_refused' AND b.name IN ('Yves','Joel','Wgmage','Kozal','Sarsam','Wgdruid','Hrdruid')
 GROUP BY 1,2,3,4 ORDER BY 1,5 DESC;
SELECT e2.id AS pull, b.name, json_extract(e.payload,'$.spell') AS spell, json_extract(e.payload,'$.rank') AS rank, COUNT(*) AS n
  FROM event e JOIN bot b ON b.guid = e.guid JOIN encounter e2 ON e.t BETWEEN e2.opened_ms AND e2.ended_ms
 WHERE e.type = 'empower' AND b.name = 'Kozal' GROUP BY 1,2,3,4;
