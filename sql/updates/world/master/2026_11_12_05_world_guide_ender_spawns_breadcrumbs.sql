-- Item 974: spawns for quest givers/enders the guide routes need, and quest-chain data fixes.

-- 1. GO 203305 Crucible of Nazsharin at the quest_poi turn-in point of 25862 (-7665, 3905), z from creature 346283 (-7665.1, 3903.96, -196.115).
DELETE FROM `gameobject` WHERE `guid` = 99307640;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(99307640,203305,0,0,0,'0',0,0,0,-1,-7665,3905,-196.115,0,0,0,0,1,120,255,1,'',NULL,0);

-- 2. Creature 42076 Lady Naz'jar at (-7311, 4431), z from creature 99275111 (-7297.65, 4440.55, -318.367).
-- 3. Creature 52234 Bwemba at the 29133 quest_poi turn-in point (-13603, -124), z 50.71 measured in the slice (.bots teleport + .bots position, vmap ground).
DELETE FROM `creature` WHERE `guid` IN (99307640, 99307641);
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(99307640,42076,0,0,0,'0',0,0,0,-1,0,0,-7311,4431,-318.367,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,0),
(99307641,52234,0,0,0,'0',0,0,0,-1,0,0,-13603,-124,50.71,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,0);

-- 4. Breadcrumbs.
INSERT INTO `quest_template_addon` (`ID`,`BreadcrumbForQuestId`) VALUES (28514,28172), (12157,12171)
ON DUPLICATE KEY UPDATE `BreadcrumbForQuestId` = VALUES(`BreadcrumbForQuestId`);
UPDATE `quest_template_addon` SET `PrevQuestID` = 0 WHERE `ID` IN (28172, 12171);

-- 5. 13084 Vandalizing Jotunheim: no forced chain into 13085.
UPDATE `quest_template_addon` SET `NextQuestID` = 0, `ExclusiveGroup` = 0 WHERE `ID` = 13084;
