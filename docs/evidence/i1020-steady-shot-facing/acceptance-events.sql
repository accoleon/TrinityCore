-- Item 1020: the acceptance counts the bot event log holds (the verifier's rows are events, not
-- Bots.log text on this branch). Newest run of the slice's file:
-- sqlite3 -readonly 'file:<stack>/logs/worldserver/bots-events.sqlite?mode=ro' < acceptance-events.sql
WITH cur AS (SELECT max(run_id) AS id FROM run),
ev AS (SELECT e.* FROM event e, cur WHERE e.run_id = cur.id),
hold AS (SELECT id, guid, t, json_extract(payload,'$.distance') AS dist, json_extract(payload,'$.moving') AS moving,
                json_extract(payload,'$.strafe') AS strafe
         FROM ev WHERE type='cast' AND json_extract(payload,'$.what')='face_hold' AND json_extract(payload,'$.spell')=56641),
paired AS (SELECT h.*,
    (SELECT x.id FROM ev x WHERE x.guid=h.guid AND x.t>=h.t AND x.type='cast' AND json_extract(x.payload,'$.what')='face_hold_end' ORDER BY x.t, x.id LIMIT 1) AS end_id,
    (SELECT x.id FROM ev x WHERE x.guid=h.guid AND x.t>=h.t AND x.type IN ('cast_verified','cast_unverified') AND json_extract(x.payload,'$.spell')=56641 ORDER BY x.t, x.id LIMIT 1) AS ver_id
  FROM hold h),
j AS (SELECT p.*, en.t AS end_t, json_extract(en.payload,'$.outcome') AS outcome, json_extract(en.payload,'$.radial_yd') AS radial,
             json_extract(en.payload,'$.distance_end') AS dist_end, v.type AS vtype, v.t AS vt
      FROM paired p LEFT JOIN ev en ON en.id=p.end_id LEFT JOIN ev v ON v.id=p.ver_id)
SELECT 'cast-end UNIT_NOT_INFRONT, any spell (cast_unverified)', count(*) FROM ev WHERE type='cast_unverified' AND payload LIKE '%UNIT_NOT_INFRONT%'
UNION ALL SELECT 'cast start UNIT_NOT_INFRONT, any spell (cast_refused)', count(*) FROM ev WHERE type='cast_refused' AND payload LIKE '%UNIT_NOT_INFRONT%'
UNION ALL SELECT 'face_hold 56641', count(*) FROM j
UNION ALL SELECT 'face_hold 56641 moving=1 distance<=5', count(*) FROM j WHERE moving=1 AND dist<=5
UNION ALL SELECT '... and cast_verified within 3 s of the cast end', count(*) FROM j WHERE moving=1 AND dist<=5 AND vtype='cast_verified' AND vt-end_t<=3000
UNION ALL SELECT '... and cast_verified within 3 s of the cast start', count(*) FROM j WHERE moving=1 AND dist<=5 AND vtype='cast_verified' AND vt-t<=3000
UNION ALL SELECT 'face_hold 56641 strafe=1', count(*) FROM j WHERE strafe=1
UNION ALL SELECT 'strafe=1 with the bot''s own radial move >= -1 yd', count(*) FROM j WHERE strafe=1 AND radial>=-1.0
UNION ALL SELECT 'strafe=1 with distance_end >= distance - 1 yd', count(*) FROM j WHERE strafe=1 AND dist_end>=dist-1.0
UNION ALL SELECT 'strafe=1 arcs (segments): max', max(json_extract(en.payload,'$.segments')) FROM j JOIN ev en ON en.id=j.end_id WHERE j.strafe=1
UNION ALL SELECT 'strafe=1 arcs (segments): average', round(avg(json_extract(en.payload,'$.segments')),2) FROM j JOIN ev en ON en.id=j.end_id WHERE j.strafe=1
UNION ALL SELECT 'strafe=1 self_approach_yd: max', round(max(json_extract(en.payload,'$.self_approach_yd')),2) FROM j JOIN ev en ON en.id=j.end_id WHERE j.strafe=1
UNION ALL SELECT 'strafe=1 max_heading_deg: max', round(max(json_extract(en.payload,'$.max_heading_deg')),2) FROM j JOIN ev en ON en.id=j.end_id WHERE j.strafe=1
UNION ALL SELECT 'strafe=1 max_centre_heading_deg: max', round(max(json_extract(en.payload,'$.max_centre_heading_deg')),2) FROM j JOIN ev en ON en.id=j.end_id WHERE j.strafe=1
UNION ALL SELECT 'strafe=1 casts with segments > 3', count(*) FROM j JOIN ev en ON en.id=j.end_id WHERE j.strafe=1 AND json_extract(en.payload,'$.segments') > 3
UNION ALL SELECT 'strafe=1 casts with self_approach_yd >= 1.0', count(*) FROM j JOIN ev en ON en.id=j.end_id WHERE j.strafe=1 AND json_extract(en.payload,'$.self_approach_yd') >= 1.0
UNION ALL SELECT 'collision probes per launch: average', round(1.0*sum(json_extract(payload,'$.probes'))/max(1,sum(json_extract(payload,'$.segments'))),2) FROM ev WHERE type='cast' AND json_extract(payload,'$.what')='face_hold_end' AND json_extract(payload,'$.segments')>0
UNION ALL SELECT 'collision probes per launch: max', max(json_extract(payload,'$.probes_max_launch')) FROM ev WHERE type='cast' AND json_extract(payload,'$.what')='face_hold_end'
UNION ALL SELECT 'face_hold_end jumped=1', count(*) FROM ev WHERE type='cast' AND json_extract(payload,'$.what')='face_hold_end' AND json_extract(payload,'$.jumped')=1
UNION ALL SELECT 'face_hold_end jumped=1 with strafe still 1', count(*) FROM ev WHERE type='cast' AND json_extract(payload,'$.what')='face_hold_end' AND json_extract(payload,'$.jumped')=1 AND json_extract(payload,'$.strafe')=1
UNION ALL SELECT 'face_hold_backward_move events', count(*) FROM ev WHERE type='cast' AND json_extract(payload,'$.what')='face_hold_backward_move'
UNION ALL SELECT 'face_hold_end outcome stale', count(*) FROM ev WHERE type='cast' AND json_extract(payload,'$.what')='face_hold_end' AND json_extract(payload,'$.outcome')='stale'
UNION ALL SELECT 'strafe_for_cast posture events', count(*) FROM ev WHERE feature='spacing' AND type='posture' AND json_extract(payload,'$.what')='strafe_for_cast';
