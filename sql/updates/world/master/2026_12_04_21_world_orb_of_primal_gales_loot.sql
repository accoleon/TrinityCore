-- Lofty Goals (66438), The Waking Shores: the Orb of Primal Gales (gameobject 377189) is a chest with no loot id and no spawn,
-- so quest item 192524 (objective 427517) cannot be collected. The loot row and the spawn come from the LoreWalker TDB:
-- gameobject_loot_template 377189 (quest-required, chance 100), spawn at map 2444 (2102.21, -783.542, 44.6665).
--
-- Adapted, not copied:
--   the guid is 99466469, the next free guid after the earlier migrations' block;
--   zoneId 13644, areaId 0 (no spawn of this tree lies near the point to read an area from);
--   spawntimesecs is 60 (inferred: the source has 300; the orb is shared by every player on the quest);
--   VerifiedBuild 0.

UPDATE `gameobject_template` SET `Data1` = 377189 WHERE `entry` = 377189;

DELETE FROM `gameobject_loot_template` WHERE `Entry` = 377189;
INSERT INTO `gameobject_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES
(377189,0,192524,100,1,1,0,1,1,'Orb of Primal Gales');

DELETE FROM `gameobject` WHERE `guid` = 99466469;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(99466469,377189,2444,13644,0,'0',0,0,0,-1,2102.21,-783.542,44.6665,4.77146,0,0,-0.685917,0.72768,60,255,1,'',NULL,0);
