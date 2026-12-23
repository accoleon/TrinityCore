-- seven quest starters with no creature row (guide defect kind starter_unspawned), so the accept
-- steps of 14410, 27238, 27685, 25862, 27629, 24694 and 29133 are no longer dead and the head quests
-- 25447, 27239, 25587, 25863, 27632, 24695 and 29150 can be taken. Coordinates from spawn-scout (wowhead point).
-- z: 36487 creature-nearby gameobject 232508 (8 yd) checked against the map file ground (91.1-91.7);
-- 38504 creature 364691 (27 yd); 41476 creature 345813 (21 yd); 47959 gameobject 206055 (7 yd), ground 111.0;
-- 41252 creature 397403 (10 yd); 52753 creature 336816 (3 yd);
-- 23569 (nearest spawn 214 yd away) = ground height of map 1 tile 36_40 (0001_36_40.map) at the point.
-- None is summoned (no smart_scripts action 12/56, creature_summon_groups row, scripts/ reference) and
-- every neighbouring spawn has PhaseId 0 / PhaseGroup 0, so the rows are unphased.

DELETE FROM `creature` WHERE `guid` IN (99275108, 99275109, 99275110, 99275111, 99275112, 99275113, 99275114);
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `spawntimesecs`, `curHealthPct`, `VerifiedBuild`) VALUES
(99275108, 36487, 1, -1736.3936, 942.3825, 91.7389, 300, 100, 69497),
(99275109, 23569, 1, -2628.33, -4314, -1.1558, 300, 100, 69497),
(99275110, 41252, 0, -4889.5874, 3765.0623, -149, 300, 100, 69497),
(99275111, 41476, 0, -7297.65, 4440.55, -318.367, 300, 100, 69497),
(99275112, 47959, 1, -9433.074, -964.8926, 111.814, 300, 100, 69497),
(99275113, 38504, 1, -7505.8657, -1457.2686, -279.469, 300, 100, 69497),
(99275114, 52753, 0, -11339.2295, -216.05, 75.2972, 300, 100, 69497);
