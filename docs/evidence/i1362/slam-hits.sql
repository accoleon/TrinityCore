-- Every Earthshatter Slam 1234021 hit on a non-tank member (Q<letter>*): the member's last front_arc avoid event before
-- the hit (age, spot), the member's position at the hit, the boss position and facing from the party tank's last
-- `spacing/posture geometry` sample on The Hoardmonger nearest in time to the hit (geo_dt_s, signed), the member's distance and bearing from the boss, the bearing
-- off the boss facing, and the member's distance from its chosen spot. reached = within 1 yd of the spot.
-- cast_facing_deg: the bearing from the boss to the tank where the tank stood at its own front_arc event of the same
-- slam (the cast start; the boss faces its victim then), with the hit's and the spot's bearing off it.
.mode list
.separator ' | '
.headers on
CREATE TEMP TABLE m AS SELECT guid, name, substr(name,1,2) AS p FROM bot WHERE name GLOB 'Q[a-g]*';
CREATE TEMP TABLE hits AS
SELECT e.t, m.p, m.name, e.x AS hx, e.y AS hy, json_extract(e.payload,'$.original') AS original,
  json_extract(e.payload,'$.health_removed') AS removed, json_extract(e.payload,'$.killed') AS killed
FROM event e JOIN m ON m.guid=e.guid
WHERE e.feature='damage' AND e.type='taken' AND json_extract(e.payload,'$.spell')=1234021 AND m.name NOT GLOB '*tank';
CREATE TEMP TABLE geo AS
SELECT e.t, m.p, json_extract(e.payload,'$.target_x') AS bx, json_extract(e.payload,'$.target_y') AS by,
  json_extract(e.payload,'$.target_facing') AS bf
FROM event e JOIN m ON m.guid=e.guid
WHERE e.feature='spacing' AND e.type='posture' AND json_extract(e.payload,'$.what')='geometry'
  AND json_extract(e.payload,'$.target')='The Hoardmonger' AND m.name GLOB '*tank';
CREATE TEMP TABLE arc AS
SELECT e.t, m.name, json_extract(e.payload,'$.spell') AS spell, json_extract(e.payload,'$.spot_x') AS sx,
  json_extract(e.payload,'$.spot_y') AS sy, json_extract(e.payload,'$.chosen') AS chosen
FROM event e JOIN m ON m.guid=e.guid
WHERE e.subsystem='Combat' AND e.feature='avoid' AND e.type='hazard' AND json_extract(e.payload,'$.what')='front_arc'
  AND json_extract(e.payload,'$.source')='The Hoardmonger';
CREATE TEMP TABLE tarc AS
SELECT e.t, m.p, e.x AS tx, e.y AS ty FROM event e JOIN m ON m.guid=e.guid
WHERE e.feature='avoid' AND e.type='hazard' AND json_extract(e.payload,'$.what')='front_arc'
  AND json_extract(e.payload,'$.source')='The Hoardmonger' AND m.name GLOB '*tank';
CREATE TEMP TABLE j AS
SELECT h.*,
  (SELECT g.t FROM geo g WHERE g.p=h.p ORDER BY abs(g.t-h.t) LIMIT 1) AS gt,
  (SELECT a.t FROM arc a WHERE a.name=h.name AND a.t<=h.t ORDER BY a.t DESC LIMIT 1) AS at,
  (SELECT a.t FROM tarc a WHERE a.p=h.p AND a.t BETWEEN h.t-4500 AND h.t ORDER BY a.t LIMIT 1) AS tt
FROM hits h;
SELECT j.p, j.name, j.t, j.killed, j.original, j.removed,
  round((j.gt - j.t)/1000.0,2) AS geo_dt_s, round(g.bx,2) AS boss_x, round(g.by,2) AS boss_y, round(degrees(g.bf),1) AS boss_facing_deg,
  round(degrees(atan2(ta.ty-g.by, ta.tx-g.bx)),1) AS cast_facing_deg,
  round(degrees(atan2(sin(atan2(j.hy-g.by, j.hx-g.bx)-atan2(ta.ty-g.by, ta.tx-g.bx)), cos(atan2(j.hy-g.by, j.hx-g.bx)-atan2(ta.ty-g.by, ta.tx-g.bx)))),1) AS hit_off_cast_deg,
  round(degrees(atan2(sin(atan2(a.sy-g.by, a.sx-g.bx)-atan2(ta.ty-g.by, ta.tx-g.bx)), cos(atan2(a.sy-g.by, a.sx-g.bx)-atan2(ta.ty-g.by, ta.tx-g.bx)))),1) AS spot_off_cast_deg,
  round(j.hx,2) AS hit_x, round(j.hy,2) AS hit_y,
  round(sqrt((j.hx-g.bx)*(j.hx-g.bx)+(j.hy-g.by)*(j.hy-g.by)),1) AS hit_yd,
  round(degrees(atan2(j.hy-g.by, j.hx-g.bx)),1) AS hit_bearing_deg,
  round(degrees(atan2(sin(atan2(j.hy-g.by, j.hx-g.bx)-g.bf), cos(atan2(j.hy-g.by, j.hx-g.bx)-g.bf))),1) AS hit_off_facing_deg,
  CASE WHEN j.at IS NULL THEN NULL ELSE round((j.t - j.at)/1000.0,2) END AS arc_age_s, a.spell AS arc_spell, a.chosen,
  round(a.sx,2) AS spot_x, round(a.sy,2) AS spot_y,
  round(degrees(atan2(sin(atan2(a.sy-g.by, a.sx-g.bx)-g.bf), cos(atan2(a.sy-g.by, a.sx-g.bx)-g.bf))),1) AS spot_off_facing_deg,
  round(sqrt((a.sx-g.bx)*(a.sx-g.bx)+(a.sy-g.by)*(a.sy-g.by)),1) AS spot_yd,
  round(sqrt((j.hx-a.sx)*(j.hx-a.sx)+(j.hy-a.sy)*(j.hy-a.sy)),2) AS from_spot_yd,
  CASE WHEN a.sx IS NOT NULL AND sqrt((j.hx-a.sx)*(j.hx-a.sx)+(j.hy-a.sy)*(j.hy-a.sy)) <= 1.0 THEN 1 ELSE 0 END AS reached
FROM j LEFT JOIN geo g ON g.p=j.p AND g.t=j.gt LEFT JOIN arc a ON a.name=j.name AND a.t=j.at
  LEFT JOIN tarc ta ON ta.p=j.p AND ta.t=j.tt
GROUP BY j.name, j.t ORDER BY j.p, j.t, j.name;
