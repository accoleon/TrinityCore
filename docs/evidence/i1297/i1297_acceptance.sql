-- Item 1297 acceptance over a slice event store: sqlite3 -header <store> ".param set :t0 <ms>" ".param set :t1 <ms>" ".read i1297_acceptance.sql"
-- Window :t0 <= t < :t1, map 33 (Shadowfang Keep).
-- 1. the melee gate's ledge_drop refusals
SELECT 'ledge_drop_gate' AS what, guid, t, round(x,2) AS x, round(y,2) AS y, round(z,2) AS z,
       json_extract(payload,'$.what') AS gate_what, json_extract(payload,'$.drop_rule') AS rule,
       round(json_extract(payload,'$.drop_dz'),2) AS drop_dz, round(json_extract(payload,'$.test_x'),2) AS test_x,
       round(json_extract(payload,'$.test_y'),2) AS test_y, round(json_extract(payload,'$.test_z'),2) AS test_z,
       round(json_extract(payload,'$.target_z'),2) AS target_z
FROM event WHERE map = 33 AND t >= :t0 AND t < :t1 AND type = 'melee_gate' AND json_extract(payload,'$.why') = 'ledge_drop' ORDER BY t;
-- 2. chase drops (motion 5) of more than 1.5 yd at the hall pack
SELECT 'hall_chase_drop' AS what, count(*) AS n FROM event
WHERE map = 33 AND t >= :t0 AND t < :t1 AND feature = 'z' AND type = 'jump' AND json_extract(payload,'$.dz') < -1.5
  AND json_extract(payload,'$.motion') = 5 AND x BETWEEN -150 AND -120 AND y BETWEEN 2145 AND 2180;
-- 3. every pocket entry: a z drop of more than 1.5 yd landing at z 90-93 inside the pocket's bounds
SELECT 'pocket_entry' AS what, guid, t, round(x,2) AS x, round(y,2) AS y, round(z,2) AS z,
       round(json_extract(payload,'$.dz'),2) AS dz, json_extract(payload,'$.motion') AS motion
FROM event WHERE map = 33 AND t >= :t0 AND t < :t1 AND feature = 'z' AND type = 'jump' AND json_extract(payload,'$.dz') < -1.5
  AND z BETWEEN 90 AND 93 AND x BETWEEN -260 AND -98 AND y BETWEEN 2085 AND 2289 ORDER BY t;
-- 4. climb backs
SELECT 'climb_back' AS what, guid, t, json_extract(payload,'$.what') AS climb, round(x,2) AS x, round(y,2) AS y, round(z,2) AS z,
       round(json_extract(payload,'$.to_z'),2) AS to_z, round(json_extract(payload,'$.dz'),2) AS dz, json_extract(payload,'$.fails') AS fails,
       json_extract(payload,'$.anchor_path_type') AS anchor_path_type
FROM event WHERE map = 33 AND t >= :t0 AND t < :t1 AND type = 'climb_back' ORDER BY t;
-- 5. cut teleports from the pocket (the item's done-when: 0)
SELECT 'pocket_teleport' AS what, count(*) AS n FROM event
WHERE map = 33 AND t >= :t0 AND t < :t1 AND feature = 'follow' AND type = 'unstick' AND json_extract(payload,'$.mode') = 'teleport'
  AND json_extract(payload,'$.from_z') BETWEEN 90 AND 93 AND json_extract(payload,'$.from_x') BETWEEN -260 AND -98
  AND json_extract(payload,'$.from_y') BETWEEN 2085 AND 2289;
-- 6. every cut teleport on map 33
SELECT 'cut_teleport' AS what, guid, t, round(json_extract(payload,'$.from_x'),2) AS from_x, round(json_extract(payload,'$.from_y'),2) AS from_y,
       round(json_extract(payload,'$.from_z'),2) AS from_z
FROM event WHERE map = 33 AND t >= :t0 AND t < :t1 AND feature = 'follow' AND type = 'unstick' AND json_extract(payload,'$.mode') = 'teleport' ORDER BY t;
