-- Den of Nalorakk (map 2825), The Heart of Rage causeway: the trash packs of Mythic Dungeon Tools groups 67-72 placed and
-- linked from pooled retail Mythic+ runs (+2..+25). A creature's spawn point is where it stands at its first damage taken
-- (at most 1 s after its first combat event), the same point in N of the 24 runs read; Wowhead sightings agree within 1 yd.
-- g67 Ruthless Totemcaller + 2 Stormbound Mystic: present, unlinked -> formation.
-- g68 Grizzled Warbringer (rider 245148) alone: 11000483 stood at (4777,-4874); retail (4670.7,-4888.6), 19 runs.
-- g69 Bonded Beasttamer + Loyal Saberfang + 2 Ruthless Totemcaller: ours stood 45 yd short at (4695,-4885), the two
-- Totemcallers on ledges 35 yd off the causeway (z -10); retail (4738.8-4740.8,-4874.9..-4886.0), 16-17 runs.
-- g70 Stormbound Mystic + 2 Bonded Beasttamer + 2 Loyal Saberfang: only the Mystic was spawned (retail: all five, 9-12 runs).
-- g71 Stormbound Mystic + Bonded Beasttamer + Loyal Saberfang + 2 Ruthless Totemcaller: only the Mystic was spawned.
-- g72 Stormbound Mystic + 2 Grizzled Warbringer: stood at (4934-4940,-4851..-4859); retail (4897.6-4903.1,-4855.5..-4865.0),
-- 17-20 runs (Wowhead's Mystic sighting 4903.3,-4859.3).
-- z is the navmesh height at each point; orientation faces the causeway's entry (west).
-- g70 Bonded Beasttamer, 10 runs
-- g70 Loyal Saberfang, 5 runs
-- g70 Bonded Beasttamer, 9 runs
-- g70 Loyal Saberfang, 12 runs
-- g71 Bonded Beasttamer, 8 runs
-- g71 Loyal Saberfang, 9 runs
-- g71 Ruthless Totemcaller, 18 runs
-- g71 Ruthless Totemcaller, 9 runs
-- pack links: the whole pack aggroes together (groupAI 3), no formation movement

DELETE FROM `creature` WHERE `guid` IN (12197000, 12197001, 12197002, 12197003, 12197004, 12197005, 12197006, 12197007);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(12197000, 245145, 2825, 16368, 16640, '1,2,8,23,205', 1, 4813.2, -4865.4, -55.53, 3.2, 7200),
(12197001, 245190, 2825, 16368, 16640, '1,2,8,23,205', 0, 4811.6, -4862.2, -55.83, 3.2, 7200),
(12197002, 245145, 2825, 16368, 16640, '1,2,8,23,205', 1, 4814.6, -4873.7, -55.74, 3.2, 7200),
(12197003, 245190, 2825, 16368, 16640, '1,2,8,23,205', 0, 4813.9, -4875.9, -55.84, 3.2, 7200),
(12197004, 245145, 2825, 16368, 16640, '1,2,8,23,205', 1, 4854.1, -4862.6, -53.68, 3.2, 7200),
(12197005, 245190, 2825, 16368, 16640, '1,2,8,23,205', 0, 4853.5, -4865.8, -53.73, 3.2, 7200),
(12197006, 245143, 2825, 16368, 16640, '1,2,8,23,205', 1, 4853.1, -4859, -53.55, 3.2, 7200),
(12197007, 245143, 2825, 16368, 16640, '1,2,8,23,205', 1, 4854.6, -4868.3, -53.73, 3.2, 7200);
UPDATE `creature` SET `position_x`=4903.1, `position_y`=-4859.9, `position_z`=-54.03, `orientation`=3.2 WHERE `guid`=11000481;
UPDATE `creature` SET `position_x`=4897.6, `position_y`=-4855.5, `position_z`=-54.91, `orientation`=3.2 WHERE `guid`=11000482;
UPDATE `creature` SET `position_x`=4670.7, `position_y`=-4888.6, `position_z`=-28, `orientation`=3.2 WHERE `guid`=11000483;
UPDATE `creature` SET `position_x`=4898.6, `position_y`=-4865, `position_z`=-54.42, `orientation`=3.2 WHERE `guid`=11000486;

DELETE FROM `creature_formations` WHERE `memberGUID` IN (11000452, 11000460, 11000468, 11000470, 11000481, 11000482, 11000486, 11000493, 11000642, 11000643, 11000644, 11000645, 12197000, 12197001, 12197002, 12197003, 12197004, 12197005, 12197006, 12197007);
INSERT INTO `creature_formations` (`leaderGUID`, `memberGUID`, `dist`, `angle`, `groupAI`) VALUES
(11000468, 11000452, 0, 0, 3),
(11000460, 11000460, 0, 0, 3),
(11000468, 11000468, 0, 0, 3),
(11000470, 11000470, 0, 0, 3),
(11000481, 11000481, 0, 0, 3),
(11000481, 11000482, 0, 0, 3),
(11000481, 11000486, 0, 0, 3),
(11000468, 11000493, 0, 0, 3),
(11000645, 11000642, 0, 0, 3),
(11000645, 11000643, 0, 0, 3),
(11000645, 11000644, 0, 0, 3),
(11000645, 11000645, 0, 0, 3),
(11000460, 12197000, 0, 0, 3),
(11000460, 12197001, 0, 0, 3),
(11000460, 12197002, 0, 0, 3),
(11000460, 12197003, 0, 0, 3),
(11000470, 12197004, 0, 0, 3),
(11000470, 12197005, 0, 0, 3),
(11000470, 12197006, 0, 0, 3),
(11000470, 12197007, 0, 0, 3);
