-- 1: one row per startup loader, guid NULL (n_with_guid = 0)
SELECT feature, type, count(*) AS n, count(guid) AS n_with_guid FROM event WHERE run_id=(SELECT max(run_id) FROM run) AND subsystem='Debug' AND feature='startup' GROUP BY 1,2;
-- 2: login events of this run
SELECT type, count(*) FROM event WHERE run_id=(SELECT max(run_id) FROM run) AND subsystem='Pool' AND feature='login' GROUP BY type;
-- 3: the teleport of Halsey to another map
SELECT subsystem||'.'||feature||'.'||type, guid, map, payload FROM event WHERE run_id=(SELECT max(run_id) FROM run) AND type='map_change';
-- reload phase of navlinks (by gm) and the run label
SELECT type, by, payload FROM event WHERE run_id=(SELECT max(run_id) FROM run) AND type='navlinks';
SELECT run_id, label FROM run WHERE run_id=(SELECT max(run_id) FROM run);
-- bots online this run
SELECT count(DISTINCT guid) AS bots_with_logins FROM event WHERE run_id=(SELECT max(run_id) FROM run) AND subsystem='Pool' AND feature='login' AND type='requested';
