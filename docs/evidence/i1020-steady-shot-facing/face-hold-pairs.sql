-- Item 1020: every face_hold of Steady Shot 56641 in the newest run of the slice's bot event log,
-- paired with its face_hold_end and the verifier's next 56641 row for the same bot.
-- sqlite3 -readonly 'file:<stack>/logs/worldserver/bots-events.sqlite?mode=ro' < face-hold-pairs.sql
.mode column
.headers on
WITH cur AS (SELECT max(run_id) AS id FROM run),
hold AS (
  SELECT e.id, e.guid, e.t, json_extract(e.payload,'$.distance') AS dist, json_extract(e.payload,'$.moving') AS moving,
         json_extract(e.payload,'$.strafe') AS strafe, json_extract(e.payload,'$.side') AS side,
         json_extract(e.payload,'$.heading_deg') AS heading, json_extract(e.payload,'$.replaced') AS replaced
  FROM event e, cur WHERE e.run_id = cur.id AND e.subsystem='Combat' AND e.feature='rotation' AND e.type='cast'
    AND json_extract(e.payload,'$.what')='face_hold' AND json_extract(e.payload,'$.spell')=56641),
paired AS (
  SELECT h.*,
    (SELECT x.id FROM event x, cur WHERE x.run_id=cur.id AND x.guid=h.guid AND x.t>=h.t AND x.type='cast'
       AND json_extract(x.payload,'$.what')='face_hold_end' ORDER BY x.t, x.id LIMIT 1) AS end_id,
    (SELECT x.id FROM event x, cur WHERE x.run_id=cur.id AND x.guid=h.guid AND x.t>=h.t AND x.type IN ('cast_verified','cast_unverified')
       AND json_extract(x.payload,'$.spell')=56641 ORDER BY x.t, x.id LIMIT 1) AS ver_id
  FROM hold h)
SELECT p.id, p.t, round(p.dist,1) AS dist, p.moving, p.strafe, p.side, round(p.heading) AS head0, p.replaced,
  json_extract(en.payload,'$.outcome') AS outcome, round(json_extract(en.payload,'$.distance_end'),1) AS dist_end,
  round(json_extract(en.payload,'$.moved_yd'),1) AS moved, round(json_extract(en.payload,'$.radial_yd'),1) AS radial,
  round(json_extract(en.payload,'$.self_approach_yd'),1) AS self_appr, round(json_extract(en.payload,'$.max_heading_deg')) AS max_head, en.t - p.t AS held_ms,
  v.type AS verifier, ifnull(json_extract(v.payload,'$.why'),'') AS why, v.t - en.t AS ver_after_end_ms, v.t - p.t AS ver_after_start_ms
FROM paired p LEFT JOIN event en ON en.id=p.end_id LEFT JOIN event v ON v.id=p.ver_id ORDER BY p.t;
