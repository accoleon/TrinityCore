-- Den of Nalorakk (map 2825) traversal, docs/reference/den-of-nalorakk.md: hub Ethereal Pyre -> the dream (six offerings
-- gate The Hoardmonger) -> Sentinel of Winter -> the snow pyre back to the hub (Cave Door opens) -> Nalorakk's arena
-- (Loa Speaker Nanea's trial, Nalorakk defeated at 1% health, Chest of Proven Valor). Scripts in den_of_nalorakk.cpp,
-- instance_den_of_nalorakk.cpp and the boss files.

-- Ethereal Pyres: the hub pyre 616377 (gossip 40087) and the snow pyre 616428 (gossip 40088, the wing pyre's menu).
UPDATE `gameobject_template` SET `ScriptName`='go_den_of_nalorakk_ethereal_pyre' WHERE `entry` IN (616377,616428);

-- The offerings: Berry Bush 244941/245750, Barrel of Apples 245716 (4 spawns), Salmon Pool 245638/245698 (spellclick
-- 1239001 / 1239300 / 1239040 / 1239227, sniffed).
UPDATE `creature_template` SET `ScriptName`='npc_den_of_nalorakk_offering' WHERE `entry` IN (244941,245750,245716,245638,245698);
UPDATE `creature_template` SET `ScriptName`='npc_den_of_nalorakk_loa_speaker_nanea' WHERE `entry`=244889;

-- Conversations. Retail's conversation ids are not known (no sniff): private ids 921901-921910. Each starts at the
-- ConversationLine head the doc names; the core follows NextConversationLineID (its 16-bit value plus 65536 for these
-- lines), which gives the doc's chains 85403->85404, 85500->85501->85502, 85219->85220, 85313->85314,
-- 85315->85316->85317, 85318->85320. The actors are added by the script (ActorIdx order).
DELETE FROM `conversation_template` WHERE `Id` BETWEEN 921901 AND 921912;
INSERT INTO `conversation_template` (`Id`,`FirstLineId`,`TextureKitId`,`Flags`,`ScriptName`,`VerifiedBuild`) VALUES
(921901,85403,0,0,'',0), -- Zul'jarra at the hub pyre
(921902,85500,0,0,'',0), -- Loa Speaker Nanea greets the party in the dream
(921903,89337,0,0,'',0), -- Nanea: an offering gathered (300984)
(921904,89333,0,0,'',0), -- Nanea: an offering gathered (300982)
(921905,89336,0,0,'',0), -- Nanea: an offering gathered (300983)
(921906,85219,0,0,'',0), -- Nanea: Offerings Acquired 6/6, the Hoardmonger
(921907,85222,0,0,'',0), -- Nanea: The Hoardmonger killed
(921908,85313,0,0,'',0), -- Nanea's spirit beside the snow pyre after the Sentinel of Winter
(921909,85315,0,0,'',0), -- Nalorakk's arena: Zul'jarra, Nanea, Nalorakk
(921910,85318,0,0,'',0); -- Loa Speaker Nanea killed: Nanea, Nalorakk
DELETE FROM `conversation_line_template` WHERE `Id` IN (85403,85404,85500,85501,85502,89333,89336,89337,85219,85220,85222,85313,85314,85315,85316,85317,85318,85320,84848,84955);
INSERT INTO `conversation_line_template` (`Id`,`UiCameraID`,`ActorIdx`,`Flags`,`ChatType`,`VerifiedBuild`) VALUES
(85403,0,0,0,0,0), -- Zul'jarra 297847 "Dis must be de fire Lilaju spoke of."
(85404,0,0,0,0,0), -- Zul'jarra 297849 "Sit and we will start de ritual--but be ready..."
(85500,0,0,0,0,0), -- Nanea 297447
(85501,0,0,0,0,0), -- Nanea 297449
(85502,0,0,0,0,0), -- Nanea 297451
(89337,0,0,0,0,0), -- Nanea 300984 "Preparin' will help you in de trial ahead."
(89333,0,0,0,0,0), -- Nanea 300982 "Good. Resources will keep you alive."
(89336,0,0,0,0,0), -- Nanea 300983 "Well done. You just might survive."
(85219,0,0,0,0,0), -- Nanea 297472
(85220,0,0,0,0,0), -- Nanea 297474
(85222,0,0,0,0,0), -- Nanea 297478
(85313,0,0,0,0,0), -- Nanea 297485 "Impressive..."
(85314,0,0,0,0,0), -- Nanea 297487 "Come back to de fire. Your last trial awaits you."
(85315,0,0,0,0,0), -- Zul'jarra 297501
(85316,0,1,0,0,0), -- Nanea 297502 "Hold. Before ya face de loa, ya must face an' kill... me."
(85317,0,2,0,0,0), -- Nalorakk 297503
(85318,0,0,0,0,0), -- Nanea 297514 "Well done, Amani cub..."
(85320,0,1,0,0,0); -- Nalorakk 297520

-- Nalorakk's two lines after the trial are ConversationLines 84848 / 84955, but each is the second line of a chain
-- (84847 -> 84848, 84954 -> 84955) whose first line's text (296840 / 296882) no source shows: they are his texts.
DELETE FROM `creature_text` WHERE `CreatureID`=246404 AND `GroupID` IN (0,1);
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Language`,`Probability`,`Emote`,`Duration`,`Sound`,`SoundPlayType`,`BroadcastTextId`,`TextRange`,`comment`) VALUES
(246404,0,0,'The last trial is at hand. Ready to test your strength and face my claws?',14,0,100,0,0,0,0,296841,0,'Nalorakk - trial passed'),
(246404,1,0,'Well done. Your strength rivals mine. The dream... ends.',12,0,100,0,0,0,0,296883,0,'Nalorakk - defeated');

-- Spawns no data source has (the doc's Open list); positions authored:
--   Loa Speaker Nanea in Nalorakk's arena - APPROXIMATE: halfway between Zul'jarra (4957.3, -4844.6) and Nalorakk
--   (5016.0, -4846.0) at the arena floor's z (theirs, -23.41), "in the middle" of video A 13:07-13:38 (frame a-787).
--   Nanea's spirit and the snow Ethereal Pyre - Zygor's exit link start (4583.8, -5181.0); z the ground there
--   (.go xyz x y: 52.18); the spirit 4.6 yd beside the pyre (video A 12:02, frame a-722).
--   Chest of Proven Valor - beside Nalorakk (video B 30:12-30:15), 9 yd in front of him, arena z.
SET @CGUID := 12190000;
DELETE FROM `creature` WHERE `guid` IN (@CGUID+1,@CGUID+2);
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`MovementType`,`VerifiedBuild`) VALUES
(@CGUID+1,244889,2825,16368,16640,'1,2,8,23,205',0,0,0,-1,0,0,4986.0,-4845.5,-23.41,3.14159,86400,0,0,0,0),
(@CGUID+2,244889,2825,16368,16390,'1,2,8,23,205',0,0,0,-1,0,0,4587.0,-5185.5,52.18,2.30,7200,0,0,0,0);

SET @OGUID := 12190000;
DELETE FROM `gameobject` WHERE `guid` IN (@OGUID+0,@OGUID+1);
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`VerifiedBuild`) VALUES
(@OGUID+0,616428,2825,16368,16390,'1,2,8,23,205',0,0,0,-1,4583.8,-5181.0,52.18,0,0,0,0,1,7200,255,1,0),
(@OGUID+1,584540,2825,16368,16640,'1,2,8,23,205',0,0,0,-1,5007.0,-4845.8,-23.41,0,0,0,0,1,86400,255,1,0);

-- Spawn groups the instance spawns on a boss state (instance_spawn_groups bossStates 8 = 1 << DONE, flags 1 = activate):
-- 12190 the snow pyre and Nanea's spirit on Sentinel of Winter (boss 1) DONE, 12191 the chest on Nalorakk (boss 2) DONE.
DELETE FROM `spawn_group_template` WHERE `groupId` IN (12190,12191);
INSERT INTO `spawn_group_template` (`groupId`,`groupName`,`groupFlags`) VALUES
(12190,'Den of Nalorakk - snow Ethereal Pyre and Loa Speaker Nanea''s spirit (Sentinel of Winter done)',4),
(12191,'Den of Nalorakk - Chest of Proven Valor (Nalorakk done)',4);
DELETE FROM `spawn_group` WHERE `groupId` IN (12190,12191);
INSERT INTO `spawn_group` (`groupId`,`spawnType`,`spawnId`) VALUES
(12190,0,@CGUID+2),
(12190,1,@OGUID+0),
(12191,1,@OGUID+1);
DELETE FROM `instance_spawn_groups` WHERE `instanceMapId`=2825 AND `spawnGroupId` IN (12190,12191);
INSERT INTO `instance_spawn_groups` (`instanceMapId`,`bossStateId`,`bossStates`,`spawnGroupId`,`flags`) VALUES
(2825,1,8,12190,1),
(2825,2,8,12191,1);

-- Chest of Proven Valor 584540: chestPersonalLoot 135694 with DungeonEncounter 3209. Nalorakk is defeated, not killed,
-- so the chest is the loot source: Nalorakk's rows (creature_loot_template 246404) as its personal loot.
DELETE FROM `gameobject_loot_template` WHERE `Entry`=135694;
INSERT INTO `gameobject_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`)
SELECT 135694,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,CONCAT('Chest of Proven Valor - ',`Comment`)
FROM `creature_loot_template` WHERE `Entry`=246404;
