-- r2 (build 0959b4b7edb6, run 10): ids over r2/bots-events.sqlite. 2b not re-run.
WITH cases(name, first_leg, result) AS (VALUES
  ('1', 6658, 6714), ('2a', 11838, 11849), ('3', 17335, 17546), ('5a (-9215,-2200,63.93)', 16909, 16936), ('5b (-9265,-2175,63.54)', 17138, 17147))
SELECT c.name, c.result,
  json_extract(r.payload,'$.outcome') outcome, ROUND(r.z,2) z, json_extract(r.payload,'$.dst_z') dst_z,
  json_extract(r.payload,'$.legs_81') legs_81, json_extract(r.payload,'$.below_ground') below_ground,
  json_extract(r.payload,'$.solid_hit') solid_hit,
  (SELECT COUNT(*) FROM event e WHERE e.guid=9 AND e.id BETWEEN c.first_leg AND c.result AND e.feature='steer' AND e.type='leg' AND json_extract(e.payload,'$.caller')='moveto') legs_issued,
  (SELECT COUNT(*) FROM event e WHERE e.guid=9 AND e.id BETWEEN c.first_leg AND c.result AND e.feature='steer' AND e.type='leg' AND json_extract(e.payload,'$.caller')='moveto' AND json_extract(e.payload,'$.leg_cause') IN ('air','air_cruise')) air_legs,
  (SELECT COUNT(*) FROM event e WHERE e.guid=9 AND e.id BETWEEN c.first_leg AND c.result AND e.feature='steer' AND e.type='blocked') blocked,
  json_extract(f.payload,'$.flying') first_leg_flying, ROUND(f.z,1) first_leg_z
FROM cases c JOIN event r ON r.id=c.result JOIN event f ON f.id=c.first_leg;
-- case 4: fall drops from z>200, landed rows with from_target_yd>3 and the next steer leg
SELECT 'fall>10 from z>200', COUNT(*) FROM event WHERE run_id=10 AND guid=9 AND feature='steer' AND type='fall' AND json_extract(payload,'$.drop')>10 AND z>200;
SELECT l.id landed_id, ROUND(json_extract(l.payload,'$.from_target_yd'),0) from_target_yd, ROUND(l.z,1) z,
  (SELECT s.id||' flying='||json_extract(s.payload,'$.flying')||' cause='||json_extract(s.payload,'$.leg_cause') FROM event s WHERE s.guid=9 AND s.feature='steer' AND s.type='leg' AND s.id>l.id ORDER BY s.id LIMIT 1) next_leg
FROM event l WHERE l.run_id=10 AND l.guid=9 AND l.feature='flight' AND l.type='leg' AND json_extract(l.payload,'$.result')='landed' AND json_extract(l.payload,'$.from_target_yd')>3;
