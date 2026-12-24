-- Harandar campaign: Watch the Den, In Search of the Problem, Can We Heal This?
-- The four talks of the first quest and their credits are rows of the quest talk credits file; this file holds what is said.
DELETE FROM `quest_template_addon` WHERE `ID` IN (86864, 86866);
INSERT INTO `quest_template_addon` (`ID`, `PrevQuestID`, `ExclusiveGroup`) VALUES
(86864, 86930, 0),
(86866, 86865, -86866);

UPDATE `creature_template` SET `faction` = 35, `npcflag` = 2, `AIName` = 'SmartAI' WHERE `entry` IN (237295, 237860);
UPDATE `creature_template` SET `faction` = 35, `npcflag` = 16777216, `AIName` = 'SmartAI' WHERE `entry` = 237393;
UPDATE `creature_template` SET `faction` = 35, `npcflag` = 2, `AIName` = 'SmartAI' WHERE `entry` = 237325;

-- Orweyna is talked to without a quest to give or take: a gossip menu, the client's default greeting, keeps her open to a player.
DELETE FROM `gossip_menu` WHERE `MenuID` = 10237234;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES
(10237234, 16777215, 0);
DELETE FROM `creature_template_gossip` WHERE `CreatureID` = 237234;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`, `VerifiedBuild`) VALUES
(237234, 10237234, 0);

-- The Afflicted Rutaani sits among the roots at the back of the small cave of Har'alnor and faces its entrance.
DELETE FROM `creature` WHERE `guid` = 99910521;
INSERT INTO `creature` (`guid`, `id`, `map`, `spawnDifficulties`, `PhaseId`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99910521, 237393, 2694, '0', 0, 0, -559.2, 1161.1, 1276.95, 3.89, 60, 0, 0);

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` = 237393;
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES
(237393, 1227725, 1, 0);

DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` IN (-99482303, 237325, 237393, 237860);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(237860, 0, 0, 0, 19, 86864, 0, 0, 0, 0, 143, 979557, 7, 'Orweyna - On quest 86864 accepted - conversation'),
(-99482303, 0, 0, 0, 19, 86865, 0, 0, 0, 0, 143, 979966, 7, 'Orweyna - On quest 86865 accepted - conversation'),
(-99482303, 0, 1, 0, 64, 0, 0, 0, 0, 0, 33, 259260, 7, 'Orweyna - On gossip hello - credit of the talk'),
(237325, 0, 0, 0, 19, 86866, 0, 0, 0, 0, 143, 985637, 7, 'Orweyna - On quest 86866 accepted - conversation'),
(237325, 0, 1, 0, 19, 86867, 0, 0, 0, 0, 143, 985650, 7, 'Orweyna - On quest 86867 accepted - conversation'),
(237393, 0, 0, 0, 8, 1227725, 0, 0, 0, 0, 134, 1236885, 7, 'Afflicted Rutaani - On Applying Alndust hit - the invoker casts the kill credit');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND `SourceId` = 0 AND `SourceEntry` IN (-99482303, 237325, 237393, 237860);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 18 AND `SourceGroup` = 237393;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 32 AND `SourceGroup` = 5 AND `SourceEntry` = 237393;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(22, 2, -99482303, 0, 0, 48, 0, 469541, 0, 0, '', 'Orweyna - talk credit only while objective 469541 is open'),
(22, 1, 237393, 0, 0, 48, 0, 459694, 0, 0, '', 'Afflicted Rutaani - only while objective 459694 is open'),
(18, 237393, 1227725, 0, 0, 48, 0, 459694, 0, 0, '', 'Afflicted Rutaani spell click: objective 459694 open'),
(32, 5, 237393, 0, 0, 47, 0, 86866, 10, 0, '', 'The Afflicted Rutaani is seen by a player on quest 86866');

-- What a player hears on the way: each of the three spheres speaks to the player who enters it, whoever came before.
DELETE FROM `areatrigger` WHERE `SpawnId` IN (99910521, 99910522, 99910523);
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `PosX`, `PosY`, `PosZ`, `Orientation`, `PhaseUseFlags`, `ScriptName`, `Comment`) VALUES
(99910521, 99910521, 1, 2694, -283.9, -529, 996.8, 0, 1, 'SmartAreaTriggerAI', 'Watch the Den (86864) - Ku''paal and Orweyna at the edge of the Den'),
(99910522, 99910522, 1, 2694, -750.6, 1203.6, 1286.3, 0, 1, 'SmartAreaTriggerAI', 'In Search of the Problem (86865) - Hannan and Byarc at Har''alnor'),
(99910523, 99910523, 1, 2694, -559.2, 1161.1, 1277, 0, 1, 'SmartAreaTriggerAI', 'Can We Heal This? (86866) - the Afflicted Rutaani');

DELETE FROM `areatrigger_create_properties` WHERE `Id` IN (99910521, 99910522, 99910523);
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `ShapeData0`, `ShapeData1`) VALUES
(99910521, 1, 99910521, 1, 20, 20),
(99910522, 1, 99910522, 1, 25, 25),
(99910523, 1, 99910523, 1, 20, 20);

DELETE FROM `areatrigger_template` WHERE `Id` IN (99910521, 99910522, 99910523);
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`) VALUES
(99910521, 1),
(99910522, 1),
(99910523, 1);

DELETE FROM `smart_scripts` WHERE `source_type` = 12 AND `entryorguid` IN (99910521, 99910522, 99910523);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(99910521, 12, 0, 0, 46, 143, 985571, 7, 'Edge of the Den - On enter with only the talk with Ku''paal open - conversation'),
(99910522, 12, 0, 0, 46, 143, 979968, 7, 'Har''alnor - On enter with quest 86865 complete - conversation'),
(99910523, 12, 0, 0, 46, 143, 982147, 7, 'Small cave - On enter with the Alndust not yet used - conversation');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND `SourceId` = 12 AND `SourceEntry` IN (99910521, 99910522, 99910523);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(22, 1, 99910521, 12, 0, 48, 0, 459374, 0, 1, '', 'Edge of the Den - after the talk with Yinaa'),
(22, 1, 99910521, 12, 0, 48, 0, 459375, 0, 1, '', 'Edge of the Den - after the talk with Naynar'),
(22, 1, 99910521, 12, 0, 48, 0, 459376, 0, 1, '', 'Edge of the Den - after the talk with Doecha'),
(22, 1, 99910521, 12, 0, 48, 0, 459812, 0, 0, '', 'Edge of the Den - while the talk with Ku''paal is open'),
(22, 1, 99910522, 12, 0, 47, 0, 86865, 2, 0, '', 'Har''alnor - only with quest 86865 complete'),
(22, 1, 99910523, 12, 0, 48, 0, 459694, 0, 0, '', 'Small cave - only while objective 459694 is open');

-- What the talks and the Alndust are answered with.
DELETE FROM `quest_objectives_completion_effect` WHERE `ObjectiveID` IN (459374, 459375, 459376, 459812, 469541, 459694);
INSERT INTO `quest_objectives_completion_effect` (`ObjectiveID`, `ConversationID`) VALUES
(459374, 981741),
(459375, 979607),
(459376, 981746),
(459812, 981759),
(469541, 985673),
(459694, 980399);

-- The dialogue. The texts and their chains are the client's ConversationLine rows; a conversation id is the id of its first line +
-- 900000: the client data holds no conversation ids for these lines. The script lets the creature in the world speak.
DELETE FROM `conversation_template` WHERE `Id` IN (979557, 979607, 981741, 981746, 985571, 981759, 979966, 985673, 979968, 985637, 982147, 980399);
DELETE FROM `conversation_actors` WHERE `ConversationId` IN (979557, 979607, 981741, 981746, 985571, 981759, 979966, 985673, 979968, 985637, 982147, 980399);
DELETE FROM `conversation_line_template` WHERE `Id` IN (79557, 79559, 79607, 79567, 79569, 81741, 81746, 85571, 85572, 81759, 81760, 79966, 85673, 85674, 85675, 85676, 85677, 85678, 85679, 85680, 85681, 85682, 85683, 79968, 79971, 85637, 85638, 85639, 85640, 85641, 85642, 85643, 85644, 85645, 85646, 82147, 80399, 80401);
INSERT INTO `conversation_template` (`Id`, `FirstLineId`, `TextureKitId`, `Flags`, `ScriptName`, `VerifiedBuild`) VALUES
(979557, 79557, 0, 0, 'conversation_harandar_foundation_of_aln', 0),
(979607, 79607, 0, 0, 'conversation_harandar_foundation_of_aln', 0),
(981741, 81741, 0, 0, 'conversation_harandar_foundation_of_aln', 0),
(981746, 81746, 0, 0, 'conversation_harandar_foundation_of_aln', 0),
(985571, 85571, 0, 0, 'conversation_harandar_foundation_of_aln', 0),
(981759, 81759, 0, 0, 'conversation_harandar_foundation_of_aln', 0),
(979966, 79966, 0, 0, 'conversation_harandar_foundation_of_aln', 0),
(985673, 85673, 0, 0, 'conversation_harandar_foundation_of_aln', 0),
(979968, 79968, 0, 0, 'conversation_harandar_foundation_of_aln', 0),
(985637, 85637, 0, 0, 'conversation_harandar_listen_to_hannan', 0),
(982147, 82147, 0, 0, 'conversation_harandar_foundation_of_aln', 0),
(980399, 80399, 0, 0, 'conversation_harandar_foundation_of_aln', 0);
INSERT INTO `conversation_line_template` (`Id`, `UiCameraID`, `ActorIdx`, `Flags`, `ChatType`, `VerifiedBuild`) VALUES
(79557, 0, 0, 0, 0, 0),
(79559, 0, 0, 0, 0, 0),
(79607, 0, 0, 0, 0, 0),
(79567, 0, 0, 0, 0, 0),
(79569, 0, 0, 0, 0, 0),
(81741, 0, 0, 0, 0, 0),
(81746, 0, 0, 0, 0, 0),
(85571, 0, 0, 0, 0, 0),
(85572, 0, 0, 0, 0, 0),
(81759, 0, 0, 0, 0, 0),
(81760, 0, 0, 0, 0, 0),
(79966, 0, 0, 0, 0, 0),
(85673, 0, 0, 0, 0, 0),
(85674, 0, 1, 0, 0, 0),
(85675, 0, 1, 0, 0, 0),
(85676, 0, 1, 0, 0, 0),
(85677, 0, 1, 0, 0, 0),
(85678, 0, 0, 0, 0, 0),
(85679, 0, 1, 0, 0, 0),
(85680, 0, 1, 0, 0, 0),
(85681, 0, 0, 0, 0, 0),
(85682, 0, 1, 0, 0, 0),
(85683, 0, 0, 0, 0, 0),
(79968, 0, 0, 0, 0, 0),
(79971, 0, 0, 0, 0, 0),
(85637, 0, 0, 0, 0, 0),
(85638, 0, 1, 0, 0, 0),
(85639, 0, 0, 0, 0, 0),
(85640, 0, 0, 0, 0, 0),
(85641, 0, 1, 0, 0, 0),
(85642, 0, 0, 0, 0, 0),
(85643, 0, 1, 0, 0, 0),
(85644, 0, 1, 0, 0, 0),
(85645, 0, 1, 0, 0, 0),
(85646, 0, 1, 0, 0, 0),
(82147, 0, 0, 0, 0, 0),
(80399, 0, 0, 0, 0, 0),
(80401, 0, 1, 0, 0, 0);
INSERT INTO `conversation_actors` (`ConversationId`, `ConversationActorId`, `ConversationActorGuid`, `Idx`, `CreatureId`, `CreatureDisplayInfoId`, `NoActorObject`, `ActivePlayerObject`, `VerifiedBuild`) VALUES
(979557, 0, 0, 0, 237860, 117116, 0, 0, 0),
(979607, 0, 0, 0, 241020, 131393, 0, 0, 0),
(981741, 0, 0, 0, 240404, 137503, 0, 0, 0),
(981746, 0, 0, 0, 255056, 138609, 0, 0, 0),
(985571, 0, 0, 0, 241045, 126051, 0, 0, 0),
(981759, 0, 0, 0, 241045, 126051, 0, 0, 0),
(979966, 0, 0, 0, 237234, 117116, 0, 0, 0),
(985673, 0, 0, 0, 237234, 117116, 0, 0, 0),
(985673, 0, 0, 1, 237284, 137497, 0, 0, 0),
(979968, 0, 0, 0, 241655, 140931, 0, 0, 0),
(985637, 0, 0, 0, 241655, 140931, 0, 0, 0),
(985637, 0, 0, 1, 237325, 117116, 0, 0, 0),
(982147, 0, 0, 0, 237393, 127946, 0, 0, 0),
(980399, 0, 0, 0, 237393, 127946, 0, 0, 0),
(980399, 0, 0, 1, 237356, 117116, 0, 0, 0);
