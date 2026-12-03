-- Every front_arc event from The Hoardmonger on a non-tank member with the escape's own numbers: the spell, the pick (chosen,
-- hold_relaxed, late), the cast's remaining ms, the picked spot's path_yd against budget_yd, and whether a damage hit
-- of that spell followed within 5 s. dist_at_end = the member's distance from the spot at cast end (the member's last
-- position event nearest to t+cast_left_ms is not stored; the hit row is the proof of not reaching).
.mode list
.separator ' | '
.headers on
SELECT m.name, e.t, json_extract(e.payload,'$.spell') AS spell, json_extract(e.payload,'$.chosen') AS chosen,
  json_extract(e.payload,'$.hold_relaxed') AS relaxed, json_extract(e.payload,'$.late') AS late,
  json_extract(e.payload,'$.cast_left_ms') AS left_ms, round(json_extract(e.payload,'$.path_yd'),1) AS path_yd,
  round(json_extract(e.payload,'$.budget_yd'),1) AS budget_yd, round(json_extract(e.payload,'$.limit_yd'),1) AS limit_yd,
  json_extract(e.payload,'$.keeps_posture') AS keeps,
  (SELECT COUNT(*) FROM event h WHERE h.guid=e.guid AND h.feature='damage' AND h.type='taken'
     AND json_extract(h.payload,'$.spell') IN (1234021) AND h.t BETWEEN e.t AND e.t+5000) AS hit
FROM event e JOIN bot m ON m.guid=e.guid
WHERE e.feature='avoid' AND e.type='hazard' AND json_extract(e.payload,'$.what')='front_arc'
  AND json_extract(e.payload,'$.source')='The Hoardmonger' AND m.name GLOB 'Q[a-g]*' AND m.name NOT GLOB '*tank'
ORDER BY spell, m.name, e.t;
