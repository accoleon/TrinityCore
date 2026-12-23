-- Each finished hunt of the two waves (suffix b: the build before the steering change of the way into The Den; suffix c: after it),
-- with the travel times to the crystal and back to the table, and every timeout, death, lost fight and failed trip between.
.mode column
.headers on
.width 9 6 8 7 8 8 9 9 6 8 6
WITH ev AS (SELECT e.id,e.t,b.name,e.feature||'.'||e.type y,e.payload FROM event e JOIN bot b USING(guid)
            WHERE e.subsystem='Prey' AND (b.name LIKE '%b' OR b.name LIKE '%c'))
SELECT h.name bot, json_extract(h.payload,'$.quest') quest, json_extract(h.payload,'$.result') result,
  round(json_extract(h.payload,'$.ms')/1000.0) hunt_s, round(json_extract(h.payload,'$.to_zone_ms')/1000.0) to_zone_s,
  round(json_extract(h.payload,'$.hunting_ms')/1000.0) hunting_s, round(json_extract(h.payload,'$.fight_ms')/1000.0) fight_s,
  (SELECT round(json_extract(p.payload,'$.ms')/1000.0) FROM ev p WHERE p.name=h.name AND p.id>h.id AND p.y='phase.end'
     AND json_extract(p.payload,'$.phase')='to_table' ORDER BY p.id LIMIT 1) to_table_s,
  json_extract(h.payload,'$.deaths') deaths, json_extract(h.payload,'$.timeouts') timeouts,
  (SELECT count(*) FROM ev p WHERE p.name=h.name AND p.y='travel.failed' AND p.t BETWEEN h.t-json_extract(h.payload,'$.ms') AND h.t+400000) failed
FROM ev h WHERE h.y='hunt.end' AND json_extract(h.payload,'$.quest') IN (91095,91098)
ORDER BY substr(h.name,-1), 2, 1;
.mode list
.headers off
SELECT 'other: '||b.name||' '||feature||'.'||type||' '||substr(payload,1,250) FROM event e JOIN bot b USING(guid)
WHERE subsystem='Prey' AND (b.name LIKE '%b' OR b.name LIKE '%c') AND (type IN ('timeout','death','lost') OR feature||'.'||type='travel.failed') ORDER BY e.id;
