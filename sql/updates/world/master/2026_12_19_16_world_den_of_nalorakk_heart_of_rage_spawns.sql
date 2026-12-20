-- Den of Nalorakk (map 2825), The Heart of Rage causeway: the trash packs of Mythic Dungeon Tools groups 67-72 placed and
-- linked from pooled retail Mythic+ runs (+2..+25). A creature's spawn point is where it stands at its first damage taken
-- (at most 1 s after its first combat event), the same point in N of the 24 runs read; Wowhead sightings agree within 1 yd.
-- Table 1 of docs/evidence/i1903al/README.md.
--   g67 Ruthless Totemcaller + 2 Stormbound Mystic: present, unlinked -> formation.
--   g68 Grizzled Warbringer (rider 245148) alone: 11000483 stood at (4777,-4874); retail (4670.7,-4888.6), 19 runs.
--   g69 Bonded Beasttamer + Loyal Saberfang + 2 Ruthless Totemcaller: ours stood 45 yd short at (4695,-4885), the two
--       Totemcallers on ledges 35 yd off the causeway (z -10); retail (4738.8-4740.8,-4874.9..-4886.0), 16-17 runs.
--   g70 Stormbound Mystic + 2 Bonded Beasttamer + 2 Loyal Saberfang: only the Mystic was spawned (retail: all five, 9-12 runs).
--   g71 Stormbound Mystic + Bonded Beasttamer + Loyal Saberfang + 2 Ruthless Totemcaller: only the Mystic was spawned.
--   g72 Stormbound Mystic + 2 Grizzled Warbringer: stood at (4934-4940,-4851..-4859); retail (4897.6-4903.1,-4855.5..-4865.0),
--       17-20 runs (Wowhead's Mystic sighting 4903.3,-4859.3).
-- z is the navmesh height at each point; orientation faces the causeway's entry (west).
SET @CGUID := 12197000;

UPDATE `creature` SET `position_x`=4670.70, `position_y`=-4888.60, `position_z`=-28.00, `orientation`=3.20 WHERE `guid`=11000483 AND `id`=245146;
UPDATE `creature` SET `position_x`=4740.40, `position_y`=-4879.30, `position_z`=-40.62, `orientation`=3.20 WHERE `guid`=11000645 AND `id`=245145;
UPDATE `creature` SET `position_x`=4740.20, `position_y`=-4882.50, `position_z`=-40.52, `orientation`=3.20 WHERE `guid`=11000643 AND `id`=245190;
UPDATE `creature` SET `position_x`=4738.80, `position_y`=-4874.90, `position_z`=-40.66, `orientation`=3.20 WHERE `guid`=11000644 AND `id`=245143;
UPDATE `creature` SET `position_x`=4740.80, `position_y`=-4886.00, `position_z`=-40.37, `orientation`=3.20 WHERE `guid`=11000642 AND `id`=245143;
UPDATE `creature` SET `position_x`=4903.10, `position_y`=-4859.90, `position_z`=-54.03, `orientation`=3.20 WHERE `guid`=11000481 AND `id`=245139;
UPDATE `creature` SET `position_x`=4897.60, `position_y`=-4855.50, `position_z`=-54.91, `orientation`=3.20 WHERE `guid`=11000482 AND `id`=245146;
UPDATE `creature` SET `position_x`=4898.60, `position_y`=-4865.00, `position_z`=-54.42, `orientation`=3.20 WHERE `guid`=11000486 AND `id`=245146;

DELETE FROM `creature` WHERE `guid` BETWEEN @CGUID+0 AND @CGUID+8;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`MovementType`,`VerifiedBuild`) VALUES
(@CGUID+0,245145,2825,16368,16640,'1,2,8,23,205',0,0,0,-1,0,1,4813.20,-4865.40,-55.53,3.20,7200,0,0,0,0), -- g70 Bonded Beasttamer, 10 runs
(@CGUID+1,245190,2825,16368,16640,'1,2,8,23,205',0,0,0,-1,0,0,4811.60,-4862.20,-55.83,3.20,7200,0,0,0,0), -- g70 Loyal Saberfang, 5 runs
(@CGUID+2,245145,2825,16368,16640,'1,2,8,23,205',0,0,0,-1,0,1,4814.60,-4873.70,-55.74,3.20,7200,0,0,0,0), -- g70 Bonded Beasttamer, 9 runs
(@CGUID+3,245190,2825,16368,16640,'1,2,8,23,205',0,0,0,-1,0,0,4813.90,-4875.90,-55.84,3.20,7200,0,0,0,0), -- g70 Loyal Saberfang, 12 runs
(@CGUID+4,245145,2825,16368,16640,'1,2,8,23,205',0,0,0,-1,0,1,4854.10,-4862.60,-53.68,3.20,7200,0,0,0,0), -- g71 Bonded Beasttamer, 8 runs
(@CGUID+5,245190,2825,16368,16640,'1,2,8,23,205',0,0,0,-1,0,0,4853.50,-4865.80,-53.73,3.20,7200,0,0,0,0), -- g71 Loyal Saberfang, 9 runs
(@CGUID+6,245143,2825,16368,16640,'1,2,8,23,205',0,0,0,-1,0,1,4853.10,-4859.00,-53.55,3.20,7200,0,0,0,0), -- g71 Ruthless Totemcaller, 18 runs
(@CGUID+7,245143,2825,16368,16640,'1,2,8,23,205',0,0,0,-1,0,1,4854.60,-4868.30,-53.73,3.20,7200,0,0,0,0); -- g71 Ruthless Totemcaller, 9 runs

-- pack links: the whole pack aggroes together (groupAI 3), no formation movement
DELETE FROM `creature_formations` WHERE `leaderGUID` IN (11000468,11000483,11000645,11000460,11000470,11000481)
    OR `memberGUID` IN (11000468,11000452,11000493,11000483,11000645,11000643,11000644,11000642,11000460,11000470,11000481,11000482,11000486)
    OR `memberGUID` BETWEEN @CGUID+0 AND @CGUID+8;
INSERT INTO `creature_formations` (`leaderGUID`,`memberGUID`,`dist`,`angle`,`groupAI`,`point_1`,`point_2`) VALUES
(11000468,11000468,0,0,3,0,0),(11000468,11000452,0,0,3,0,0),(11000468,11000493,0,0,3,0,0),
(11000645,11000645,0,0,3,0,0),(11000645,11000643,0,0,3,0,0),(11000645,11000644,0,0,3,0,0),(11000645,11000642,0,0,3,0,0),
(11000460,11000460,0,0,3,0,0),(11000460,@CGUID+0,0,0,3,0,0),(11000460,@CGUID+1,0,0,3,0,0),(11000460,@CGUID+2,0,0,3,0,0),(11000460,@CGUID+3,0,0,3,0,0),
(11000470,11000470,0,0,3,0,0),(11000470,@CGUID+4,0,0,3,0,0),(11000470,@CGUID+5,0,0,3,0,0),(11000470,@CGUID+6,0,0,3,0,0),(11000470,@CGUID+7,0,0,3,0,0),
(11000481,11000481,0,0,3,0,0),(11000481,11000482,0,0,3,0,0),(11000481,11000486,0,0,3,0,0);
