WITH cases(name, first_leg, result) AS (VALUES
  ('1 (pre-commit build)', 1831, 1868), ('1 (3b3ab3f)', 5346, 5363), ('2a', 2032, 2065), ('2b', 3869, 3911), ('2b (late start)', 2736, 2776), ('3', 4798, 5099))
SELECT c.name, c.result,
  json_extract(r.payload,'$.outcome') outcome, ROUND(r.z,2) z, json_extract(r.payload,'$.dst_z') dst_z,
  json_extract(r.payload,'$.legs_81') legs_81, json_extract(r.payload,'$.below_ground') below_ground,
  json_extract(r.payload,'$.solid_hit') solid_hit,
  (SELECT COUNT(*) FROM event e WHERE e.guid=9 AND e.id BETWEEN c.first_leg AND c.result AND e.feature='steer' AND e.type='leg' AND json_extract(e.payload,'$.caller')='moveto') legs_issued,
  (SELECT COUNT(*) FROM event e WHERE e.guid=9 AND e.id BETWEEN c.first_leg AND c.result AND e.feature='steer' AND e.type='leg' AND json_extract(e.payload,'$.leg_cause') IN ('air','air_cruise')) air_legs,
  (SELECT COUNT(*) FROM event e WHERE e.guid=9 AND e.id BETWEEN c.first_leg-50 AND c.result AND e.feature='steer' AND e.type='blocked') blocked,
  json_extract(f.payload,'$.flying') first_leg_flying, ROUND(f.z,1) first_leg_z
FROM cases c JOIN event r ON r.id=c.result JOIN event f ON f.id=c.first_leg;
