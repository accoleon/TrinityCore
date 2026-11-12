-- roadmap vplan 931 rev 1, run against the slice's events DB (archive copy: bots-events.sqlite); MAX(run_id) = run 10 (0959b4b7edb6).
SELECT 'vplan1', (COUNT(*) > 0) FROM event WHERE run_id = (SELECT MAX(run_id) FROM run) AND subsystem = 'Travel' AND feature = 'steer' AND type = 'leg';
SELECT 'vplan2', COUNT(*) FROM event WHERE run_id = (SELECT MAX(run_id) FROM run) AND subsystem = 'Travel' AND feature = 'steer' AND type = 'leg' AND json_extract(payload, '$.flying') = 1 AND (json_extract(payload, '$.path_type') & 16) != 0;
SELECT 'vplan3', COUNT(*) FROM event WHERE run_id = (SELECT MAX(run_id) FROM run) AND subsystem = 'Travel' AND feature = 'steer' AND type = 'blocked' AND json_extract(payload, '$.flying') = 1 AND json_extract(payload, '$.tries') NOT LIKE '%air%';
-- the same three over every fixed-build run (2..10)
SELECT 'all-fixed-runs', SUM(type='leg'), SUM(type='leg' AND json_extract(payload,'$.flying')=1 AND (json_extract(payload,'$.path_type')&16)!=0),
  SUM(type='blocked' AND json_extract(payload,'$.flying')=1 AND json_extract(payload,'$.tries') NOT LIKE '%air%'),
  SUM(type='leg' AND json_extract(payload,'$.leg_cause') IN ('air','air_cruise')), SUM(type='air_land' AND json_extract(payload,'$.cleared')=1)
FROM event WHERE run_id >= 2 AND subsystem='Travel' AND feature='steer';
