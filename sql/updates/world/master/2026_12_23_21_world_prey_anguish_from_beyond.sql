-- Prey: Anguish from Beyond (96528) in the Crypt of the Lost Warrior (area 16996, UiMap 2641, on map 0): the relics, the Revenant
-- Prey, the Servants of Ral'kala, Ral'kala's lines and the Escape Rope. Counts, lines and places are read from three retail videos
-- (docs/evidence/i1378i/tomb-video.md); a value marked "estimate" has no source. The entrance is open: the crypt is part of the isle.

UPDATE `quest_template_addon` SET `ScriptName` = 'quest_prey_anguish_from_beyond' WHERE `ID` = 96528;

-- Sanctum Attendant Ethrandil stands on the threshold of the crypt, not on the hill above it (video)
UPDATE `creature` SET `position_z` = 129.66 WHERE `guid` = 99483001 AND `id` = 265529;

-- Creatures: level of the isle, 1 gold 70 silver to 2 gold 10 silver each (video: 1 gold 70 silver from one kill)
UPDATE `creature_template` SET `faction` = 14, `AIName` = 'SmartAI' WHERE `entry` IN (265515,265566);
UPDATE `creature_template_difficulty` SET `ContentTuningID` = 5381, `GoldMin` = 17000, `GoldMax` = 21000 WHERE `DifficultyID` = 0 AND `Entry` IN (265515,265566);
DELETE FROM `creature_template_addon` WHERE `entry` = 265515;
INSERT INTO `creature_template_addon` (`entry`,`auras`) VALUES (265515,'1295172');
DELETE FROM `creature_text` WHERE `CreatureID` IN (265515,265529,265566);
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Language`,`Probability`,`Emote`,`Duration`,`Sound`,`SoundPlayType`,`BroadcastTextId`,`TextRange`,`comment`) VALUES
(265515,0,0,'So cold...',12,0,100,0,0,0,0,0,0,'Revenant Prey - aggro'),
(265515,0,1,'You... again?',12,0,100,0,0,0,0,0,0,'Revenant Prey - aggro'),
(265515,0,2,'Astalor!',12,0,100,0,0,0,0,0,0,'Revenant Prey - aggro'),
(265515,0,3,'Not this time!',12,0,100,0,0,0,0,0,0,'Revenant Prey - aggro'),
(265515,0,4,'Crystal... burns!',12,0,100,0,0,0,0,0,0,'Revenant Prey - aggro'),
(265529,0,0,'Your crystal... These ruins. I wonder if Magister Astalor knew this would happen?',12,0,100,0,0,0,0,315188,0,'Sanctum Attendant Ethrandil - 96528 accepted'),
(265566,0,0,'Your master is unwelcome here.',12,0,100,0,0,0,0,0,0,'Servant of Ral''kala - aggro'),
(265566,0,1,'You spit at death...',12,0,100,0,0,0,0,0,0,'Servant of Ral''kala - aggro');
-- The chance of a line and the spell timers are estimates. The Revenants' cast "Smash" is missing: no spell of that name has a cast time.
DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` IN (265515,265566);
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`action_type`,`action_param1`,`action_param2`,`target_type`,`comment`) VALUES
(265515,0,0,0,4,0,40,0,0,0,0,0,1,0,0,7,'Revenant Prey - On Aggro - Say Line 0'),
(265566,0,0,0,4,0,60,0,0,0,0,0,1,0,0,7,'Servant of Ral''kala - On Aggro - Say Line 0'),
(265566,0,1,0,0,0,100,0,0,500,3000,3500,11,198407,64,2,'Servant of Ral''kala - In Combat - Cast Necrotic Bolt'),
(265566,0,2,0,0,0,100,0,3000,4000,14000,17000,11,1258667,0,2,'Servant of Ral''kala - In Combat - Cast Deathly Decay');

-- "video" is a place where the video's player fought, from its map coordinates; "estimate" fills the hall the route guide names
-- (56.12,49.75), which the videos pass by. Respawn after 60 s is an estimate.
DELETE FROM `creature` WHERE `guid` BETWEEN 99842101 AND 99842140;
INSERT INTO `creature` (`guid`,`id`,`map`,`spawnDifficulties`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`MovementType`,`VerifiedBuild`) VALUES
(99842101,265515,0,'0',6827.47,-11987.65,129.49,0.00,60,3,1,0), -- video
(99842102,265515,0,'0',6824.98,-11943.25,128.97,1.40,60,3,1,0), -- video
(99842103,265515,0,'0',6820.28,-11916.68,129.03,2.80,60,3,1,0), -- video
(99842104,265515,0,'0',6825.81,-11918.34,129.03,4.20,60,3,1,0), -- video
(99842105,265515,0,'0',6852.37,-11922.08,129.17,5.60,60,3,1,0), -- video
(99842106,265515,0,'0',6855.14,-11915.44,129.17,0.72,60,3,1,0), -- video
(99842107,265515,0,'0',6863.99,-11911.29,121.09,2.12,60,3,1,0), -- video
(99842108,265515,0,'0',6942.57,-11916.68,98.79,3.52,60,3,1,0), -- video
(99842109,265515,0,'0',6960.27,-11915.44,95.45,4.92,60,3,1,0), -- video
(99842110,265515,0,'0',6958.34,-11920.83,95.46,0.04,60,3,1,0), -- video
(99842111,265515,0,'0',6966.91,-11885.15,93.97,1.44,60,3,1,0), -- video
(99842112,265515,0,'0',6955.29,-11882.24,93.97,2.84,60,3,1,0), -- video
(99842113,265515,0,'0',6949.48,-11869.38,93.97,4.24,60,3,1,0), -- video
(99842114,265515,0,'0',6972.17,-11861.08,93.97,5.64,60,3,1,0), -- video
(99842115,265515,0,'0',6898.3,-11846.55,94.0,0.76,60,0,0,0), -- estimate
(99842116,265515,0,'0',6884.47,-11836.17,94.0,2.16,60,0,0,0), -- estimate
(99842121,265566,0,'0',6867.87,-11918.76,121.09,0.00,60,0,0,0), -- video
(99842122,265566,0,'0',6932.88,-11917.6,101.94,1.40,60,0,0,0), -- video
(99842123,265566,0,'0',6961.93,-11873.11,94.01,2.80,60,0,0,0), -- video
(99842124,265566,0,'0',6890.69,-11842.9,94.0,4.20,60,0,0,0); -- estimate

-- Potent Ossified Relic: clickable on the quest, gone for the player who used it. Display (that of the isle's relics) and lock are stand-ins.
DELETE FROM `gameobject_template` WHERE `entry` = 653484;
INSERT INTO `gameobject_template` (`entry`,`type`,`displayId`,`name`,`IconName`,`castBarCaption`,`unk1`,`size`,`Data0`,`Data1`,`Data5`,`Data20`,`VerifiedBuild`) VALUES
(653484,10,39278,'Potent Ossified Relic','','','',1,43,96528,1,1,0);
DELETE FROM `gameobject` WHERE `guid` BETWEEN 99842101 AND 99842140;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`spawnDifficulties`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`VerifiedBuild`) VALUES
(99842101,653484,0,'0',6797.29,-11974.62,129.48,0,1,60,255,1,0), -- video
(99842102,653484,0,'0',6832.51,-11984.29,129.64,0,1,60,255,1,0), -- video
(99842103,653484,0,'0',6816.71,-11999.81,129.63,0,1,60,255,1,0), -- video
(99842104,653484,0,'0',6824.1,-11960.59,129.65,0,1,60,255,1,0), -- video
(99842105,653484,0,'0',6819.7,-11952.29,128.97,0,1,60,255,1,0), -- video
(99842106,653484,0,'0',6832.29,-11945.32,128.97,0,1,60,255,1,0), -- video
(99842107,653484,0,'0',6818.09,-11913.49,128.98,0,1,60,255,1,0), -- video
(99842108,653484,0,'0',6834.0,-11918.88,129.04,0,1,60,255,1,0), -- video
(99842109,653484,0,'0',6852.01,-11919.71,129.17,0,1,60,255,1,0), -- video
(99842110,653484,0,'0',6851.79,-11903.11,129.17,0,1,60,255,1,0), -- video
(99842111,653484,0,'0',6859.79,-11922.29,121.09,0,1,60,255,1,0), -- video
(99842112,653484,0,'0',6875.09,-11924.9,121.09,0,1,60,255,1,0), -- video
(99842113,653484,0,'0',6870.61,-11931.5,122.11,0,1,60,255,1,0), -- video
(99842114,653484,0,'0',6954.6,-11923.62,95.5,0,1,60,255,1,0), -- video
(99842115,653484,0,'0',6966.3,-11920.71,95.4,0,1,60,255,1,0), -- video
(99842116,653484,0,'0',6978.01,-11876.6,95.35,0,1,60,255,1,0), -- video
(99842117,653484,0,'0',6941.71,-11879.29,95.55,0,1,60,255,1,0), -- video
(99842118,653484,0,'0',6920.21,-11890.29,95.44,0,1,60,255,1,0), -- video
(99842119,653484,0,'0',6980.69,-11864.52,95.43,0,1,60,255,1,0), -- video
(99842120,653484,0,'0',6902.17,-11853.19,93.97,0,1,60,255,1,0), -- estimate
(99842121,653484,0,'0',6878.93,-11829.95,93.97,0,1,60,255,1,0), -- estimate
(99842122,653484,0,'0',6890.0,-11800.9,95.53,0,1,60,255,1,0); -- estimate

-- The quest's two hidden area objectives: Ral'kala speaks where each player first enters. Places from the video, radii estimates.
DELETE FROM `areatrigger_template` WHERE `Id` IN (42918,42920) AND `IsCustom` = 0;
INSERT INTO `areatrigger_template` (`Id`,`IsCustom`,`Flags`,`VerifiedBuild`) VALUES (42918,0,0,0),(42920,0,0,0);
DELETE FROM `areatrigger_create_properties` WHERE `Id` IN (9137801,9137802) AND `IsCustom` = 1;
INSERT INTO `areatrigger_create_properties` (`Id`,`IsCustom`,`AreaTriggerId`,`IsAreatriggerCustom`,`Flags`,`Shape`,`ShapeData0`,`ShapeData1`,`VerifiedBuild`) VALUES
(9137801,1,42918,0,0,0,8,8,0),
(9137802,1,42920,0,0,0,14,14,0);
DELETE FROM `areatrigger` WHERE `SpawnId` IN (9137801,9137802);
INSERT INTO `areatrigger` (`SpawnId`,`AreaTriggerCreatePropertiesId`,`IsCustom`,`MapId`,`SpawnDifficulties`,`PosX`,`PosY`,`PosZ`,`Orientation`,`Comment`) VALUES
(9137801,9137801,1,0,'0',6826.37,-11941.58,128.97,0,'Crypt of the Lost Warrior - first room of the revenants'),
(9137802,9137802,1,0,'0',6960.55,-11874.77,94.01,0,'Crypt of the Lost Warrior - burial hall');

-- Ral'kala's lines (broadcast_text 312311, 312320, 312313). Retail's conversation ids are unknown: private ids.
DELETE FROM `conversation_template` WHERE `Id` IN (9213781,9213782,9213783);
INSERT INTO `conversation_template` (`Id`,`FirstLineId`,`TextureKitId`,`Flags`,`ScriptName`,`VerifiedBuild`) VALUES
(9213781,93826,0,0,'',0),(9213782,93827,0,0,'',0),(9213783,93825,0,0,'',0);
DELETE FROM `conversation_line_template` WHERE `Id` IN (93825,93826,93827);
INSERT INTO `conversation_line_template` (`Id`,`UiCameraID`,`ActorIdx`,`Flags`,`ChatType`,`VerifiedBuild`) VALUES
(93825,0,0,0,0,0),(93826,0,0,0,0,0),(93827,0,0,0,0,0);
DELETE FROM `conversation_actors` WHERE `ConversationId` IN (9213781,9213782,9213783);
INSERT INTO `conversation_actors` (`ConversationId`,`ConversationActorId`,`ConversationActorGuid`,`Idx`,`CreatureId`,`CreatureDisplayInfoId`,`NoActorObject`,`ActivePlayerObject`,`VerifiedBuild`) VALUES
(9213781,0,0,0,258928,141198,0,0,0),(9213782,0,0,0,258928,141198,0,0,0),(9213783,0,0,0,258928,141198,0,0,0);

-- Escape Rope: 1295294 shows the button in the crypt while the quest is complete and not turned in; it returns to the entrance stairs.
DELETE FROM `spell_area` WHERE `spell` = 1295294;
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`quest_end`,`aura_spell`,`racemask`,`gender`,`flags`,`quest_start_status`,`quest_end_status`) VALUES
(1295294,16996,96528,0,0,0,2,3,2,0);
DELETE FROM `spell_target_position` WHERE `ID` = 1295291;
INSERT INTO `spell_target_position` (`ID`,`EffectIndex`,`OrderIndex`,`MapID`,`PositionX`,`PositionY`,`PositionZ`,`VerifiedBuild`) VALUES
(1295291,0,0,0,6793.5,-11981.01,129.48,0);
