-- Den of Nalorakk (map 2825), The Heart of Rage causeway: the trash packs of Mythic Dungeon Tools groups 67-72 placed and
-- linked from pooled retail Warcraft Logs Mythic+ runs (first-seen positions of each enemy unit), Wowhead sightings and the
-- addon's pack lists (docs/evidence/i1903al/README.md, table 1).
--   g67 Ruthless Totemcaller + 2 Stormbound Mystic: present, unlinked -> formation.
--   g68 Grizzled Warbringer alone: our 11000483 stood at (4777,-4874); retail meets it at (4646,-4871) in every run.
--   g69 Bonded Beasttamer + Loyal Saberfang + 2 Ruthless Totemcaller: the Beasttamer shoots first from (4740.4,-4879.3) in
--       8 runs (Wowhead 4741.0,-4879.1); ours stood 45 yd short at (4695,-4884); the two Totemcallers stood on ledges 35 yd
--       off the causeway (z -10), where no retail run or sighting has them.
--   g70 Stormbound Mystic + 2 Bonded Beasttamer + 2 Loyal Saberfang: only the Mystic was spawned.
--   g71 Stormbound Mystic + Bonded Beasttamer + Loyal Saberfang + 2 Ruthless Totemcaller: only the Mystic was spawned.
--   g72 Stormbound Mystic + 2 Grizzled Warbringer: present, unlinked -> formation.
-- z is the navmesh height at each point.
SET @CGUID := 12197000;

-- g68, g69: moved spawns
UPDATE `creature` SET `position_x`=4646.50, `position_y`=-4871.00, `position_z`=-28.25, `orientation`=3.20 WHERE `guid`=11000483 AND `id`=245146;
UPDATE `creature` SET `position_x`=4740.40, `position_y`=-4879.30, `position_z`=-40.62, `orientation`=3.20 WHERE `guid`=11000645 AND `id`=245145;
UPDATE `creature` SET `position_x`=4746.00, `position_y`=-4879.70, `position_z`=-40.66, `orientation`=3.20 WHERE `guid`=11000643 AND `id`=245190;
UPDATE `creature` SET `position_x`=4744.50, `position_y`=-4874.00, `position_z`=-40.66, `orientation`=3.20 WHERE `guid`=11000644 AND `id`=245143;
UPDATE `creature` SET `position_x`=4744.50, `position_y`=-4884.50, `position_z`=-40.28, `orientation`=3.20 WHERE `guid`=11000642 AND `id`=245143;

-- g70, g71: missing spawns
DELETE FROM `creature` WHERE `guid` BETWEEN @CGUID+0 AND @CGUID+8;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`MovementType`,`VerifiedBuild`) VALUES
(@CGUID+0,245145,2825,16368,16640,'1,2,8,23,205',0,0,0,-1,0,1,4813.20,-4865.40,-55.53,3.20,7200,0,0,0,0), -- g70 Bonded Beasttamer: first Shoot from here in 16 runs (Wowhead 4813.3,-4864.9)
(@CGUID+1,245190,2825,16368,16640,'1,2,8,23,205',0,0,0,-1,0,0,4811.00,-4867.60,-55.59,3.20,7200,0,0,0,0), -- g70 Loyal Saberfang beside it (Wowhead sightings 4816.0,-4864.5, spread 12 yd)
(@CGUID+2,245145,2825,16368,16640,'1,2,8,23,205',0,0,0,-1,0,1,4814.60,-4873.70,-55.74,3.20,7200,0,0,0,0), -- g70 Bonded Beasttamer: first Shoot from here in 13 runs (Wowhead 4815.2,-4873.4)
(@CGUID+3,245190,2825,16368,16640,'1,2,8,23,205',0,0,0,-1,0,0,4812.40,-4876.00,-55.82,3.20,7200,0,0,0,0), -- g70 Loyal Saberfang beside it
(@CGUID+4,245145,2825,16368,16640,'1,2,8,23,205',0,0,0,-1,0,1,4854.10,-4862.60,-53.68,3.20,7200,0,0,0,0), -- g71 Bonded Beasttamer: first Shoot from here in 27 runs (Wowhead 4854.2,-4862.1)
(@CGUID+5,245190,2825,16368,16640,'1,2,8,23,205',0,0,0,-1,0,0,4852.00,-4865.00,-53.73,3.20,7200,0,0,0,0), -- g71 Loyal Saberfang beside it (Wowhead sightings 4863.7,-4862.6)
(@CGUID+6,245143,2825,16368,16640,'1,2,8,23,205',0,0,0,-1,0,1,4864.00,-4860.00,-53.73,3.20,7200,0,0,0,0), -- g71 Ruthless Totemcaller (Wowhead sightings 4868.7,-4862.9, spread 18 yd; first Magma Totem 4854-4863)
(@CGUID+7,245143,2825,16368,16640,'1,2,8,23,205',0,0,0,-1,0,1,4864.00,-4869.00,-53.73,3.20,7200,0,0,0,0); -- g71 Ruthless Totemcaller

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
