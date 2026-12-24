-- Harandar campaign: The Frenzied March, Cull and Burn, Stem the Tides. The Emergency Rootway in The Den, the Lightfrenzy Portalways of
-- Lightbloom Lash'ra, the dialogue, and which Orweyna and Halduron Brightwing a player sees at which step.
-- The Lightbleached Rootbones are loot rows of the quest item creature loot file. The click on an Eversong Rootway and its other
-- spawn are rows of the portals file; the click credits the talk objective by itself.
-- Sources: the quest map points (the rootway, seven of the portalways), quest videos that show the player's coordinates (the landing
-- point, the other portalways). Estimates: orientations, the points of Halduron Brightwing in The Den and of Lieutenant Valria, the
-- time a portalway burns and its respawn time, the radius of the dialogue's area.
-- Expeditious Retreat and A Last Resort need both quests of the exclusive group.
DELETE FROM `quest_template_addon` WHERE `ID` IN (86883, 86884, 86885, 86887, 86891);
INSERT INTO `quest_template_addon` (`ID`, `PrevQuestID`, `ExclusiveGroup`) VALUES
(86883, 86890, 0),
(86884, 86883, -86884),
(86885, 86883, -86884),
(86887, 86884, 0),
(86891, 86884, 0);

UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` IN (237361, 237465, 241742);
UPDATE `creature_template` SET `npcflag` = 16777216, `unit_flags` = 768, `AIName` = 'SmartAI' WHERE `entry` = 244828;
UPDATE `creature_template` SET `npcflag` = 1 WHERE `entry` = 244775;

-- A portalway is a plant; its yellow portal is the aura.
DELETE FROM `creature_template_addon` WHERE `entry` = 244828;
INSERT INTO `creature_template_addon` (`entry`, `auras`) VALUES
(244828, '1236171');

DELETE FROM `creature` WHERE `guid` BETWEEN 99910610 AND 99910624;
INSERT INTO `creature` (`guid`, `id`, `map`, `spawnDifficulties`, `PhaseId`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `npcflag`, `unit_flags`, `unit_flags2`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99910610, 241900, 2694, '0', 0, 0, -281, -458, 934.1, 0.63, 16777216, 768, 67110912, 300, 0, 0),
(99910611, 250363, 2694, '0', 0, 1, -268.5, -457, 934.1, 3.2, NULL, NULL, NULL, 300, 0, 0),
(99910612, 244775, 0, '0', 0, 1, 6426, -5716.5, 253.7, 0.1, NULL, NULL, NULL, 300, 0, 0),
(99910613, 244828, 0, '0', 0, 0, 6451, -5630, 212.4, 5.2, NULL, NULL, NULL, 30, 0, 0),
(99910614, 244828, 0, '0', 0, 0, 6403, -5605, 205.1, 5.5, NULL, NULL, NULL, 30, 0, 0),
(99910615, 244828, 0, '0', 0, 0, 6345, -5631, 211.1, 0.0, NULL, NULL, NULL, 30, 0, 0),
(99910616, 244828, 0, '0', 0, 0, 6397.7, -5563, 191.2, 4.7, NULL, NULL, NULL, 30, 0, 0),
(99910617, 244828, 0, '0', 0, 0, 6404.6, -5528.5, 188.5, 4.7, NULL, NULL, NULL, 30, 0, 0),
(99910618, 244828, 0, '0', 0, 0, 6342, -5535, 185.4, 0.0, NULL, NULL, NULL, 30, 0, 0),
(99910619, 244828, 0, '0', 0, 0, 6460.5, -5551.1, 193.4, 5.5, NULL, NULL, NULL, 30, 0, 0),
(99910620, 244828, 0, '0', 0, 0, 6575, -5600, 209.5, 3.6, NULL, NULL, NULL, 30, 0, 0),
(99910621, 244828, 0, '0', 0, 0, 6501, -5725, 242.7, 1.6, NULL, NULL, NULL, 30, 0, 0),
(99910622, 244828, 0, '0', 0, 0, 6439, -5446, 178.3, 4.7, NULL, NULL, NULL, 30, 0, 0),
(99910623, 244828, 0, '0', 0, 0, 6368, -5467, 173.7, 4.7, NULL, NULL, NULL, 30, 0, 0),
(99910624, 244828, 0, '0', 0, 0, 6399, -5666, 216.8, 0.8, NULL, NULL, NULL, 30, 0, 0);

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` = 244828;
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES
(244828, 1236150, 1, 0);

DELETE FROM `spell_script_names` WHERE `ScriptName` = 'spell_harandar_eversong_rootway';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1234985, 'spell_harandar_eversong_rootway');

DELETE FROM `npc_text` WHERE `ID` = 16777379;
INSERT INTO `npc_text` (`ID`, `Probability0`, `BroadcastTextID0`) VALUES
(16777379, 1, 291037);
DELETE FROM `gossip_menu` WHERE `MenuID` = 10244775;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES
(10244775, 16777379, 0);
DELETE FROM `creature_template_gossip` WHERE `CreatureID` = 244775;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`, `VerifiedBuild`) VALUES
(244775, 10244775, 0);

DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` IN (237361, 237465, 241742, 244828);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(241742, 0, 0, 0, 19, 86883, 143, 980682, 0, 7, 'Orweyna - On quest 86883 accepted - conversation'),
(237361, 0, 0, 0, 19, 86884, 143, 979586, 0, 7, 'Orweyna - On quest 86884 accepted after 86885 - conversation'),
(237465, 0, 0, 0, 19, 86885, 143, 979586, 0, 7, 'Halduron Brightwing - On quest 86885 accepted after 86884 - conversation'),
(244828, 0, 0, 1, 8, 1236150, 83, 16777216, 0, 1, 'Lightfrenzy Portalway - On Culling - no further spell click'),
(244828, 0, 1, 2, 61, 0, 11, 1282219, 2, 1, 'Lightfrenzy Portalway - Linked - it burns'),
(244828, 0, 2, 0, 61, 0, 41, 6000, 30, 1, 'Lightfrenzy Portalway - Linked - despawn and respawn');

-- What Halduron Brightwing says to a player who comes near him: on the arrival, and with both quests done.
DELETE FROM `areatrigger` WHERE `SpawnId` = 99910531;
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `PosX`, `PosY`, `PosZ`, `Orientation`, `PhaseUseFlags`, `ScriptName`, `Comment`) VALUES
(99910531, 99910531, 1, 0, 6432, -5716, 252, 0, 1, 'SmartAreaTriggerAI', 'Lightbloom Lash''ra - Orweyna and Halduron Brightwing at the rootway');
DELETE FROM `areatrigger_create_properties` WHERE `Id` = 99910531;
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `ShapeData0`, `ShapeData1`) VALUES
(99910531, 1, 99910531, 1, 12, 12);
DELETE FROM `areatrigger_template` WHERE `Id` = 99910531;
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`) VALUES
(99910531, 1);
DELETE FROM `smart_scripts` WHERE `source_type` = 12 AND `entryorguid` = 99910531;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(99910531, 12, 0, 0, 46, 143, 979583, 7, 'Lightbloom Lash''ra - On enter with quest 86883 complete - conversation'),
(99910531, 12, 1, 0, 46, 143, 979608, 7, 'Lightbloom Lash''ra - On enter with quests 86884 and 86885 complete - conversation');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND ((`SourceId` = 0 AND `SourceEntry` IN (237361, 237465, 241742, 244828)) OR (`SourceId` = 12 AND `SourceEntry` = 99910531));
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 18 AND `SourceGroup` = 244828;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 32 AND `SourceGroup` = 5 AND `SourceEntry` IN (237361, 237465, 241742, 241900, 244380, 244775, 244828, 250363);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `Comment`) VALUES
(22, 1, 237361, 0, 0, 47, 0, 86885, 74, 0, '', 0, 'Orweyna - only with quest 86885 taken'),
(22, 1, 237465, 0, 0, 47, 0, 86884, 74, 0, '', 0, 'Halduron Brightwing - only with quest 86884 taken'),
(22, 1, 99910531, 12, 0, 47, 0, 86883, 2, 0, '', 0, 'Lightbloom Lash''ra - only with quest 86883 complete'),
(22, 2, 99910531, 12, 0, 47, 0, 86884, 2, 0, '', 0, 'Lightbloom Lash''ra - only with quest 86884 complete'),
(22, 2, 99910531, 12, 0, 47, 0, 86885, 2, 0, '', 0, 'Lightbloom Lash''ra - only with quest 86885 complete'),
(18, 244828, 1236150, 0, 0, 47, 0, 86885, 8, 0, '', 0, 'Lightfrenzy Portalway spell click: quest 86885 incomplete'),
(32, 5, 244828, 0, 0, 47, 0, 86885, 8, 0, '', 0, 'The Lightfrenzy Portalways are seen while quest 86885 is incomplete'),
(32, 5, 244828, 0, 1, 47, 0, 86885, 2, 0, '', 0, 'Lightfrenzy Portalway - or with the quest complete'),
(32, 5, 244828, 0, 1, 1, 1, 1282219, 0, 0, '', 0, 'Lightfrenzy Portalway - while it still burns'),
(32, 5, 241900, 0, 0, 51, 1, 5, 241900, 99910610, '', 1, 'The Eversong Rootway outside The Den is always seen'),
(32, 5, 241900, 0, 1, 47, 0, 86883, 10, 0, '', 0, 'The Emergency Rootway in The Den is seen with quest 86883 taken'),
(32, 5, 244380, 0, 0, 47, 0, 86883, 10, 0, '', 1, 'The Eversong Rootway in The Den makes way for the Emergency Rootway'),
(32, 5, 241742, 0, 0, 51, 1, 5, 241742, 99482484, '', 0, 'Orweyna before the council'),
(32, 5, 241742, 0, 0, 47, 0, 86890, 10, 0, '', 0, 'Orweyna before the council - with quest 86890 taken'),
(32, 5, 241742, 0, 1, 51, 1, 5, 241742, 99482485, '', 0, 'Orweyna by the rootway'),
(32, 5, 241742, 0, 1, 47, 0, 86890, 66, 0, '', 0, 'Orweyna by the rootway - after the council was addressed'),
(32, 5, 241742, 0, 1, 47, 0, 86883, 64, 0, '', 1, 'Orweyna by the rootway - until quest 86883 is turned in'),
(32, 5, 250363, 0, 0, 51, 1, 5, 250363, 99910611, '', 1, 'Halduron Brightwing before the council is always seen'),
(32, 5, 250363, 0, 1, 47, 0, 86890, 66, 0, '', 0, 'Halduron Brightwing by the rootway - after the council was addressed'),
(32, 5, 250363, 0, 1, 47, 0, 86883, 64, 0, '', 1, 'Halduron Brightwing by the rootway - until quest 86883 is turned in'),
(32, 5, 237361, 0, 0, 51, 1, 5, 237361, 99482320, '', 0, 'Orweyna at the rootway'),
(32, 5, 237361, 0, 0, 47, 0, 86883, 66, 0, '', 0, 'Orweyna at the rootway - with quest 86883 complete'),
(32, 5, 237361, 0, 0, 47, 0, 86887, 1, 0, '', 0, 'Orweyna at the rootway - until quests 86887 and 86891 are both taken'),
(32, 5, 237361, 0, 1, 51, 1, 5, 237361, 99482320, '', 0, 'Orweyna at the rootway'),
(32, 5, 237361, 0, 1, 47, 0, 86883, 66, 0, '', 0, 'Orweyna at the rootway - with quest 86883 complete'),
(32, 5, 237361, 0, 1, 47, 0, 86891, 1, 0, '', 0, 'Orweyna at the rootway - until quests 86887 and 86891 are both taken'),
(32, 5, 237465, 0, 0, 51, 1, 5, 237465, 99482322, '', 0, 'Halduron Brightwing at the rootway'),
(32, 5, 237465, 0, 0, 47, 0, 86883, 66, 0, '', 0, 'Halduron Brightwing at the rootway - with quest 86883 complete'),
(32, 5, 237465, 0, 0, 47, 0, 86887, 1, 0, '', 0, 'Halduron Brightwing at the rootway - until quests 86887 and 86891 are both taken'),
(32, 5, 237465, 0, 1, 51, 1, 5, 237465, 99482322, '', 0, 'Halduron Brightwing at the rootway'),
(32, 5, 237465, 0, 1, 47, 0, 86883, 66, 0, '', 0, 'Halduron Brightwing at the rootway - with quest 86883 complete'),
(32, 5, 237465, 0, 1, 47, 0, 86891, 1, 0, '', 0, 'Halduron Brightwing at the rootway - until quests 86887 and 86891 are both taken'),
(32, 5, 244775, 0, 0, 47, 0, 86883, 66, 0, '', 0, 'Lieutenant Valria at the rootway - with quest 86883 complete'),
(32, 5, 244775, 0, 0, 47, 0, 86887, 1, 0, '', 0, 'Lieutenant Valria at the rootway - until quests 86887 and 86891 are both taken'),
(32, 5, 244775, 0, 1, 47, 0, 86883, 66, 0, '', 0, 'Lieutenant Valria at the rootway - with quest 86883 complete'),
(32, 5, 244775, 0, 1, 47, 0, 86891, 1, 0, '', 0, 'Lieutenant Valria at the rootway - until quests 86887 and 86891 are both taken'),
(32, 5, 237361, 0, 2, 51, 1, 5, 237361, 99482319, '', 0, 'Orweyna at the Suncrown Tree'),
(32, 5, 237361, 0, 2, 47, 0, 86887, 74, 0, '', 0, 'Orweyna at the Suncrown Tree - from quest 86887 on'),
(32, 5, 237361, 0, 3, 51, 1, 5, 237361, 99482319, '', 0, 'Orweyna at the Suncrown Tree'),
(32, 5, 237361, 0, 3, 47, 0, 86891, 74, 0, '', 0, 'Orweyna at the Suncrown Tree - from quest 86891 on'),
(32, 5, 237361, 0, 4, 51, 1, 5, 237361, 99482321, '', 0, 'Orweyna in Lightbloom Lash''ra'),
(32, 5, 237361, 0, 4, 47, 0, 86894, 74, 0, '', 0, 'Orweyna in Lightbloom Lash''ra - from quest 86894 on'),
(32, 5, 237465, 0, 2, 51, 1, 5, 237465, 99482324, '', 0, 'Halduron Brightwing in Lightbloom Lash''ra'),
(32, 5, 237465, 0, 2, 47, 0, 86894, 74, 0, '', 0, 'Halduron Brightwing in Lightbloom Lash''ra - from quest 86894 on'),
(32, 5, 237361, 0, 5, 51, 1, 5, 237361, 99482321, '', 0, 'Orweyna in Lightbloom Lash''ra'),
(32, 5, 237361, 0, 5, 47, 0, 86896, 74, 0, '', 0, 'Orweyna in Lightbloom Lash''ra - from quest 86896 on'),
(32, 5, 237465, 0, 3, 51, 1, 5, 237465, 99482324, '', 0, 'Halduron Brightwing in Lightbloom Lash''ra'),
(32, 5, 237465, 0, 3, 47, 0, 86896, 74, 0, '', 0, 'Halduron Brightwing in Lightbloom Lash''ra - from quest 86896 on'),
(32, 5, 237465, 0, 4, 51, 1, 5, 237465, 99482323, '', 0, 'Halduron Brightwing in Silvermoon City is always seen');

-- The texts are the client's ConversationLine rows; a conversation id is the id of its first line + 900000.
DELETE FROM `conversation_template` WHERE `Id` IN (980682, 979583, 979586, 979608);
INSERT INTO `conversation_template` (`Id`, `FirstLineId`, `TextureKitId`, `Flags`, `ScriptName`, `VerifiedBuild`) VALUES
(980682, 80682, 0, 0, 'conversation_harandar_foundation_of_aln', 0),
(979583, 79583, 0, 0, 'conversation_harandar_foundation_of_aln', 0),
(979586, 79586, 0, 0, 'conversation_harandar_foundation_of_aln', 0),
(979608, 79608, 0, 0, 'conversation_harandar_foundation_of_aln', 0);
DELETE FROM `conversation_line_template` WHERE `Id` IN (80682, 79583, 79586, 79587, 79608);
INSERT INTO `conversation_line_template` (`Id`, `UiCameraID`, `ActorIdx`, `Flags`, `ChatType`, `VerifiedBuild`) VALUES
(80682, 0, 0, 0, 0, 0),
(79583, 0, 0, 0, 0, 0),
(79586, 0, 0, 0, 0, 0),
(79587, 0, 1, 0, 0, 0),
(79608, 0, 0, 0, 0, 0);
DELETE FROM `conversation_actors` WHERE `ConversationId` IN (980682, 979583, 979586, 979608);
INSERT INTO `conversation_actors` (`ConversationId`, `ConversationActorId`, `ConversationActorGuid`, `Idx`, `CreatureId`, `CreatureDisplayInfoId`, `NoActorObject`, `ActivePlayerObject`, `VerifiedBuild`) VALUES
(980682, 0, 0, 0, 241742, 117116, 0, 0, 0),
(979583, 0, 0, 0, 237465, 137217, 0, 0, 0),
(979586, 0, 0, 0, 237361, 117116, 0, 0, 0),
(979586, 0, 0, 1, 237465, 137217, 0, 0, 0),
(979608, 0, 0, 0, 237465, 137217, 0, 0, 0);
