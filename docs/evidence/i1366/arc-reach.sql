-- Every front_arc avoid event from The Hoardmonger on a non-tank member: the member's distance from the boss
-- (boss position from the party tank's nearest `spacing/posture geometry` sample), the seconds since the first
-- front_arc event of the same slam in the party (lead_s: 0 = the first member to react), and whether a
-- 1234021 hit on the member followed within 5 s.
.mode list
.separator ' | '
.headers on
CREATE TEMP TABLE m AS SELECT guid, name, substr(name,1,2) AS p FROM bot WHERE name GLOB 'Q[a-g]*';
CREATE TEMP TABLE geo AS SELECT e.t, m.p, json_extract(e.payload,'$.target_x') AS bx, json_extract(e.payload,'$.target_y') AS by
  FROM event e JOIN m ON m.guid=e.guid WHERE e.feature='spacing' AND json_extract(e.payload,'$.what')='geometry'
  AND json_extract(e.payload,'$.target')='The Hoardmonger' AND m.name GLOB '*tank';
CREATE TEMP TABLE arc AS SELECT e.t, m.p, m.name, e.x, e.y, m.guid FROM event e JOIN m ON m.guid=e.guid
  WHERE e.feature='avoid' AND e.type='hazard' AND json_extract(e.payload,'$.what')='front_arc'
  AND json_extract(e.payload,'$.source')='The Hoardmonger';
SELECT a.p, a.name, a.t,
  round(a.t - (SELECT MIN(b.t) FROM arc b WHERE b.p=a.p AND b.t BETWEEN a.t-4500 AND a.t), 0)/1000.0 AS lead_s,
  round((SELECT sqrt((a.x-g.bx)*(a.x-g.bx)+(a.y-g.by)*(a.y-g.by)) FROM geo g WHERE g.p=a.p ORDER BY abs(g.t-a.t) LIMIT 1),1) AS boss_yd,
  (SELECT COUNT(*) FROM event h WHERE h.guid=a.guid AND h.feature='damage' AND h.type='taken' AND json_extract(h.payload,'$.spell')=1234021 AND h.t BETWEEN a.t AND a.t+5000) AS hit
FROM arc a WHERE a.name NOT GLOB '*tank' ORDER BY a.p, a.t;
