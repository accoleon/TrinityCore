-- Relinquishing Relics (86902) and The Sunwalker Path (86845): the defenders at the Sunwell who take the relics, Alonsus Faol's portal
-- from the Court of the Phoenix to Hammerfall and the dialogue. The order of the lines, the options of the gossip and who stands with whom
-- are those of retail videos; the texts and their chains are the client's BroadcastText and ConversationLine rows. A conversation id is the id
-- of its first line + 900000: the client data holds no conversation ids for these lines.

-- The defenders stand where the guides talk to them, in the places of four Sunwell Channelers. Aelyse's place is the map point of the quest;
-- those of her companions, of Prophet Velen's turn and of Arator beside Faol are estimates, and so is which of the many Arators this is.
DELETE FROM `creature` WHERE `guid` BETWEEN 99402150 AND 99402158;
INSERT INTO `creature` (`guid`, `id`, `map`, `spawnDifficulties`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99402150, 248323, 0, '0', 1, 10989.60, -4627.41, 34.12, 0.37, 120, 0, 0),
(99402151, 248326, 0, '0', 1, 11000.10, -4643.73, 34.12, 0.99, 120, 0, 0),
(99402152, 248322, 0, '0', 1, 10993.40, -4599.25, 34.12, 5.67, 120, 0, 0),
(99402153, 248321, 0, '0', 1, 11003.00, -4587.09, 34.12, 5.18, 120, 0, 0),
(99402154, 239623, 0, '0', 1, 10988.10, -4612.00, 34.12, 6.20, 120, 0, 0),
(99402155, 248408, 0, '0', 1, 10990.00, -4583.00, 34.12, 5.40, 120, 0, 0),
(99402156, 248416, 0, '0', 0, 10992.60, -4581.80, 34.12, 3.60, 120, 0, 0),
(99402157, 248325, 0, '0', 1, 10989.20, -4579.90, 34.12, 4.90, 120, 0, 0),
(99402158, 251851, 0, '0', 0, 10776.80, -4612.20, 35.40, 4.20, 120, 0, 0);

UPDATE `creature_template` SET `npcflag` = 1, `AIName` = '', `ScriptName` = 'npc_sunwell_relic_recipient' WHERE `entry` IN (248321, 248322, 248323, 248326);
UPDATE `creature_template` SET `faction` = 35, `npcflag` = 1, `KillCredit1` = 0, `AIName` = '', `ScriptName` = 'npc_prophet_velen_sunwell_relics' WHERE `entry` = 239623;
UPDATE `creature_template` SET `npcflag` = 1, `AIName` = '', `ScriptName` = 'npc_aelyse_sunwell' WHERE `entry` = 248408;
UPDATE `creature_template` SET `npcflag` = 1 WHERE `entry` IN (248325, 248416);
UPDATE `creature_template` SET `faction` = 35, `npcflag` = 3, `AIName` = '', `ScriptName` = 'npc_alonsus_faol_court_of_the_phoenix' WHERE `entry` = 251355;
UPDATE `creature_template` SET `AIName` = '', `ScriptName` = 'npc_hammerfall_companion' WHERE `entry` IN (246413, 248348);

-- Who the player sees when: the defenders from the turn-in of Infusion of Hope to the turn-in of The Sunwalker Path, and the four
-- channelers whose places they take before and after that. Of the Faols in the Court of the Phoenix one is seen at a time.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 32 AND `SourceGroup` = 5 AND `SourceEntry` IN (237563, 239623, 240240, 240747, 244557, 248321, 248322, 248323, 248325, 248326, 248408, 248416, 251355, 251851);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(32, 5, 239623, 0, 47, 0, 92136, 64, 0, 0, 'Prophet Velen at the Sunwell visible if Infusion of Hope is rewarded'),
(32, 5, 239623, 0, 47, 0, 86845, 64, 0, 1, 'Prophet Velen at the Sunwell visible if The Sunwalker Path is not rewarded'),
(32, 5, 239623, 1, 47, 0, 86902, 10, 0, 0, 'Prophet Velen at the Sunwell visible if Relinquishing Relics is taken'),
(32, 5, 248321, 0, 47, 0, 92136, 64, 0, 0, 'Mehlar Dawnblade at the Sunwell visible if Infusion of Hope is rewarded'),
(32, 5, 248321, 0, 47, 0, 86845, 64, 0, 1, 'Mehlar Dawnblade at the Sunwell visible if The Sunwalker Path is not rewarded'),
(32, 5, 248321, 1, 47, 0, 86902, 10, 0, 0, 'Mehlar Dawnblade at the Sunwell visible if Relinquishing Relics is taken'),
(32, 5, 248322, 0, 47, 0, 92136, 64, 0, 0, 'Salandria at the Sunwell visible if Infusion of Hope is rewarded'),
(32, 5, 248322, 0, 47, 0, 86845, 64, 0, 1, 'Salandria at the Sunwell visible if The Sunwalker Path is not rewarded'),
(32, 5, 248322, 1, 47, 0, 86902, 10, 0, 0, 'Salandria at the Sunwell visible if Relinquishing Relics is taken'),
(32, 5, 248323, 0, 47, 0, 92136, 64, 0, 0, 'Taelia Fordragon at the Sunwell visible if Infusion of Hope is rewarded'),
(32, 5, 248323, 0, 47, 0, 86845, 64, 0, 1, 'Taelia Fordragon at the Sunwell visible if The Sunwalker Path is not rewarded'),
(32, 5, 248323, 1, 47, 0, 86902, 10, 0, 0, 'Taelia Fordragon at the Sunwell visible if Relinquishing Relics is taken'),
(32, 5, 248325, 0, 47, 0, 92136, 64, 0, 0, 'Mariella Ward at the Sunwell visible if Infusion of Hope is rewarded'),
(32, 5, 248325, 0, 47, 0, 86845, 64, 0, 1, 'Mariella Ward at the Sunwell visible if The Sunwalker Path is not rewarded'),
(32, 5, 248325, 1, 47, 0, 86902, 10, 0, 0, 'Mariella Ward at the Sunwell visible if Relinquishing Relics is taken'),
(32, 5, 248326, 0, 47, 0, 92136, 64, 0, 0, 'Valunei at the Sunwell visible if Infusion of Hope is rewarded'),
(32, 5, 248326, 0, 47, 0, 86845, 64, 0, 1, 'Valunei at the Sunwell visible if The Sunwalker Path is not rewarded'),
(32, 5, 248326, 1, 47, 0, 86902, 10, 0, 0, 'Valunei at the Sunwell visible if Relinquishing Relics is taken'),
(32, 5, 248408, 0, 47, 0, 92136, 64, 0, 0, 'Aelyse at the Sunwell visible if Infusion of Hope is rewarded'),
(32, 5, 248408, 0, 47, 0, 86845, 64, 0, 1, 'Aelyse at the Sunwell visible if The Sunwalker Path is not rewarded'),
(32, 5, 248408, 1, 47, 0, 86902, 10, 0, 0, 'Aelyse at the Sunwell visible if Relinquishing Relics is taken'),
(32, 5, 248416, 0, 47, 0, 92136, 64, 0, 0, 'Calia Menethil at the Sunwell visible if Infusion of Hope is rewarded'),
(32, 5, 248416, 0, 47, 0, 86845, 64, 0, 1, 'Calia Menethil at the Sunwell visible if The Sunwalker Path is not rewarded'),
(32, 5, 248416, 1, 47, 0, 86902, 10, 0, 0, 'Calia Menethil at the Sunwell visible if Relinquishing Relics is taken'),
(32, 5, 237563, 0, 47, 0, 92136, 64, 0, 1, 'Sunwell Channeler visible if Infusion of Hope is not rewarded'),
(32, 5, 237563, 0, 47, 0, 86902, 10, 0, 1, 'Sunwell Channeler visible if Relinquishing Relics is not taken'),
(32, 5, 237563, 1, 47, 0, 86845, 64, 0, 0, 'Sunwell Channeler visible if The Sunwalker Path is rewarded'),
(32, 5, 237563, 1, 47, 0, 86902, 10, 0, 1, 'Sunwell Channeler visible if Relinquishing Relics is not taken'),
(32, 5, 237563, 2, 51, 1, 5, 237563, 99402000, 1, 'Sunwell Channeler visible if in none of the places of the defenders'),
(32, 5, 237563, 2, 51, 1, 5, 237563, 99402001, 1, 'Sunwell Channeler visible if in none of the places of the defenders'),
(32, 5, 237563, 2, 51, 1, 5, 237563, 99402008, 1, 'Sunwell Channeler visible if in none of the places of the defenders'),
(32, 5, 237563, 2, 51, 1, 5, 237563, 99402009, 1, 'Sunwell Channeler visible if in none of the places of the defenders'),
(32, 5, 251355, 0, 47, 0, 92136, 74, 0, 0, 'Alonsus Faol in the Court of the Phoenix visible if Infusion of Hope is taken or rewarded'),
(32, 5, 251355, 0, 47, 0, 86845, 64, 0, 1, 'Alonsus Faol in the Court of the Phoenix visible if The Sunwalker Path is not rewarded'),
(32, 5, 251355, 1, 47, 0, 86902, 74, 0, 0, 'Alonsus Faol in the Court of the Phoenix visible if Relinquishing Relics is taken or rewarded'),
(32, 5, 251355, 1, 47, 0, 86845, 64, 0, 1, 'Alonsus Faol in the Court of the Phoenix visible if The Sunwalker Path is not rewarded'),
(32, 5, 251355, 2, 47, 0, 86845, 10, 0, 0, 'Alonsus Faol in the Court of the Phoenix visible if The Sunwalker Path is taken'),
(32, 5, 251851, 0, 47, 0, 92136, 66, 0, 0, 'Arator in the Court of the Phoenix visible if Infusion of Hope is complete or rewarded'),
(32, 5, 251851, 0, 47, 0, 86845, 64, 0, 1, 'Arator in the Court of the Phoenix visible if The Sunwalker Path is not rewarded'),
(32, 5, 251851, 1, 47, 0, 86902, 74, 0, 0, 'Arator in the Court of the Phoenix visible if Relinquishing Relics is taken or rewarded'),
(32, 5, 251851, 1, 47, 0, 86845, 64, 0, 1, 'Arator in the Court of the Phoenix visible if The Sunwalker Path is not rewarded'),
(32, 5, 251851, 2, 47, 0, 86845, 10, 0, 0, 'Arator in the Court of the Phoenix visible if The Sunwalker Path is taken'),
(32, 5, 240240, 0, 47, 0, 86839, 64, 0, 1, 'Alonsus Faol visible if Relics of Light''s Hope is not rewarded'),
(32, 5, 240747, 0, 47, 0, 86845, 10, 0, 1, 'Alonsus Faol in Hammerfall visible if The Sunwalker Path is not taken'),
(32, 5, 244557, 0, 51, 1, 5, 244557, 99482596, 1, 'Arator visible if not at the Sunwell'),
(32, 5, 244557, 1, 47, 0, 86902, 10, 0, 1, 'Arator at the Sunwell visible if Relinquishing Relics is not taken');

-- Gossip. Faol's option opens the portal.
DELETE FROM `npc_text` WHERE `ID` IN (923962300, 923962301, 924832100, 924832200, 924832300, 924832500, 924832600, 924840800, 924841600, 925135500, 925135501);
INSERT INTO `npc_text` (`ID`, `Probability0`, `BroadcastTextID0`) VALUES
(923962300, 1, 300817),
(923962301, 1, 300816),
(924832100, 1, 294106),
(924832200, 1, 294101),
(924832300, 1, 293977),
(924832500, 1, 294225),
(924832600, 1, 294109),
(924840800, 1, 294222),
(924841600, 1, 294224),
(925135500, 1, 300813),
(925135501, 1, 280415);
DELETE FROM `gossip_menu` WHERE `MenuID` IN (923962300, 924832100, 924832200, 924832300, 924832500, 924832600, 924840800, 924841600, 925135500);
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(923962300, 923962300),
(924832100, 924832100),
(924832200, 924832200),
(924832300, 924832300),
(924832500, 924832500),
(924832600, 924832600),
(924840800, 924840800),
(924841600, 924841600),
(925135500, 925135500),
(925135500, 925135501);
DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (923962300, 924832100, 924832200, 924832300, 924832500, 924832600, 924840800, 924841600, 925135500);
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionNpc`, `OptionText`, `Flags`) VALUES
(923962300, 136038, 0, 0, '<Give Velen the remaining relics to distribute.>', 1),
(924832100, 134854, 0, 0, 'This is Uther''s kit from his work as a healer. You should have it, and let its Light support you.', 1),
(924832200, 134853, 0, 0, 'Take this sword. It has a great deal of Light within it, but needs a new cause.', 1),
(924832300, 134818, 0, 0, 'I have a relic to sustain you. It''s Mara Fordragon''s prayer book.', 1),
(924832600, 134855, 0, 0, 'Vindicator Maraad found peace and strength from this meditation crystal.', 1),
(925135500, 135480, 0, 0, '<Tell Alonsus you are ready to go to Hammerfall.>', 1);
DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (239623, 248321, 248322, 248323, 248325, 248326, 248408, 248416, 251355);
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(239623, 923962300),
(248321, 924832100),
(248322, 924832200),
(248323, 924832300),
(248325, 924832500),
(248326, 924832600),
(248408, 924840800),
(248416, 924841600),
(251355, 925135500);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` IN (14, 15) AND `SourceGroup` IN (923962300, 924832100, 924832200, 924832300, 924832500, 924832600, 924840800, 924841600, 925135500);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(15, 924832100, 0, 0, 47, 86902, 8, 0, 0, 'Mehlar Dawnblade - Gossip option if Relinquishing Relics is in progress'),
(15, 924832100, 0, 0, 48, 463457, 0, 0, 0, 'Mehlar Dawnblade - Gossip option if the relic is not yet given'),
(15, 924832200, 0, 0, 47, 86902, 8, 0, 0, 'Salandria - Gossip option if Relinquishing Relics is in progress'),
(15, 924832200, 0, 0, 48, 463456, 0, 0, 0, 'Salandria - Gossip option if the relic is not yet given'),
(15, 924832300, 0, 0, 47, 86902, 8, 0, 0, 'Taelia Fordragon - Gossip option if Relinquishing Relics is in progress'),
(15, 924832300, 0, 0, 48, 463366, 0, 0, 0, 'Taelia Fordragon - Gossip option if the relic is not yet given'),
(15, 924832600, 0, 0, 47, 86902, 8, 0, 0, 'Valunei - Gossip option if Relinquishing Relics is in progress'),
(15, 924832600, 0, 0, 48, 463455, 0, 0, 0, 'Valunei - Gossip option if the relic is not yet given'),
(15, 923962300, 0, 0, 47, 86902, 8, 0, 0, 'Prophet Velen - Gossip option if Relinquishing Relics is in progress'),
(15, 923962300, 0, 0, 48, 464391, 0, 0, 0, 'Prophet Velen - Gossip option if the relic is not yet given'),
(15, 923962300, 0, 0, 48, 463366, 0, 1, 0, 'Prophet Velen - Gossip option if Taelia has a relic'),
(15, 923962300, 0, 0, 48, 463455, 0, 1, 0, 'Prophet Velen - Gossip option if Valunei has a relic'),
(15, 923962300, 0, 0, 48, 463456, 0, 1, 0, 'Prophet Velen - Gossip option if Salandria has a relic'),
(15, 923962300, 0, 0, 48, 463457, 0, 1, 0, 'Prophet Velen - Gossip option if Mehlar has a relic'),
(14, 925135500, 925135501, 0, 47, 86845, 10, 0, 0, 'Alonsus Faol - Text if The Sunwalker Path is taken'),
(14, 925135500, 925135500, 0, 47, 86845, 10, 0, 1, 'Alonsus Faol - Text if The Sunwalker Path is not taken'),
(15, 925135500, 0, 0, 47, 86845, 8, 0, 0, 'Alonsus Faol - Gossip option if The Sunwalker Path is in progress'),
(15, 925135500, 0, 0, 48, 462444, 0, 0, 0, 'Alonsus Faol - Gossip option if the portal is not yet open');

-- The portal (Borrowed Portal) credits the way to Hammerfall and leads before its western gate, on the map where Sunwalker Dezco and
-- the rest of the campaign stand. A player sees it once it has been opened for that player. The landing spot is an estimate from a retail video.
DELETE FROM `gameobject` WHERE `guid` = 99402150;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `spawnDifficulties`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99402150, 570777, 0, '0', 10772.40, -4613.33, 35.40, 0.8, 0, 0, 0.3894183, 0.9210610, 120, 255, 1);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 32 AND `SourceGroup` = 8 AND `SourceEntry` = 570777;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(32, 8, 570777, 0, 48, 462444, 0, 1, 0, 'Borrowed Portal to Hammerfall visible once it is opened for the player');
DELETE FROM `spell_target_position` WHERE `ID` = 1227094;
INSERT INTO `spell_target_position` (`ID`, `EffectIndex`, `OrderIndex`, `MapID`, `PositionX`, `PositionY`, `PositionZ`, `Orientation`) VALUES
(1227094, 1, 0, 0, -1076.00, -3553.00, 52.50, 0.15);

-- Lines by place: Faol at the player's return with the relics handed out, the commanders at the way out of the Sunwell and the arrival in
-- Hammerfall. The places and radii are estimates.
DELETE FROM `areatrigger` WHERE `SpawnId` IN (99880040, 99880041, 99880042);
DELETE FROM `areatrigger_create_properties` WHERE `Id` IN (99880040, 99880041, 99880042) AND `IsCustom` = 1;
DELETE FROM `areatrigger_template` WHERE `Id` IN (99880040, 99880041, 99880042) AND `IsCustom` = 1;
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`, `Flags`, `ActionSetId`, `ActionSetFlags`, `VerifiedBuild`) VALUES
(99880040, 1, 0, 0, 0, 0),
(99880041, 1, 0, 0, 0, 0),
(99880042, 1, 0, 0, 0, 0);
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Flags`, `AnimId`, `Shape`, `ShapeData0`, `ShapeData1`, `ScriptName`) VALUES
(99880040, 1, 99880040, 1, 0, -1, 0, 35, 35, 'SmartAreaTriggerAI'),
(99880041, 1, 99880041, 1, 0, -1, 0, 15, 15, 'SmartAreaTriggerAI'),
(99880042, 1, 99880042, 1, 0, -1, 0, 15, 15, 'at_hammerfall_portal_arrival');
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `SpawnDifficulties`, `PosX`, `PosY`, `PosZ`, `Orientation`, `ScriptName`, `Comment`) VALUES
(99880040, 99880040, 1, 0, '0', 10774.80, -4616.03, 35.40, 0, 'SmartAreaTriggerAI', 'Relinquishing Relics - Alonsus Faol in the Court of the Phoenix'),
(99880041, 99880041, 1, 0, '0', 10938.00, -4616.00, 37.50, 0, 'SmartAreaTriggerAI', 'Relinquishing Relics - way out of the Sunwell'),
(99880042, 99880042, 1, 0, '0', -1076.00, -3553.00, 52.50, 0, 'at_hammerfall_portal_arrival', 'The Sunwalker Path - before the gate of Hammerfall');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND `SourceEntry` IN (99880040, 99880041) AND `SourceId` = 12;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionValue1`, `ConditionValue2`, `NegativeCondition`, `Comment`) VALUES
(22, 1, 99880040, 12, 0, 47, 86902, 2, 0, 'Faol speaks if Relinquishing Relics is complete'),
(22, 1, 99880041, 12, 0, 47, 86902, 2, 0, 'The commanders speak if Relinquishing Relics is complete');

DELETE FROM `smart_scripts` WHERE `entryorguid` IN (99880040, 99880041) AND `source_type` = 12;
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (86845, 86902) AND `source_type` = 5;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_param1`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(99880040, 12, 0, 0, 46, 0, 100, 0, 0, 0, 0, 0, 143, 985611, 0, 7, 0, 0, 0, 0, 0, 'Relinquishing Relics, Alonsus Faol - On unit enter - Create conversation'),
(99880041, 12, 0, 0, 46, 0, 100, 0, 0, 0, 0, 0, 143, 984345, 0, 7, 0, 0, 0, 0, 0, 'Relinquishing Relics, way out of the Sunwell - On unit enter - Create conversation'),
(86902, 5, 0, 0, 47, 0, 100, 0, 0, 0, 0, 0, 143, 985609, 0, 7, 0, 0, 0, 0, 0, 'Relinquishing Relics - On accepted - Create conversation'),
(86845, 5, 0, 0, 47, 0, 100, 0, 0, 0, 0, 0, 143, 982187, 0, 7, 0, 0, 0, 0, 0, 'The Sunwalker Path - On accepted - Create conversation');

-- Each quest opens the next one.
DELETE FROM `quest_template_addon` WHERE `ID` IN (86845, 86902);
INSERT INTO `quest_template_addon` (`ID`, `PrevQuestID`, `ScriptName`) VALUES
(86845, 86902, 'SmartQuest'),
(86902, 92136, 'SmartQuest');

-- The dialogue. A line without a broadcast text is a pause. The portrait cameras are those the sniffed lines of speakers with the same model use.
DELETE FROM `conversation_template` WHERE `Id` IN (980026, 982187, 983620, 983621, 983622, 983623, 984345, 985608, 985609, 985611);
DELETE FROM `conversation_actors` WHERE `ConversationId` IN (980026, 982187, 983620, 983621, 983622, 983623, 984345, 985608, 985609, 985611);
DELETE FROM `conversation_line_template` WHERE `Id` IN (80026, 80027, 91426, 91427, 82187, 82188, 85808, 83620, 83613, 83615, 83621, 83614, 83622, 83616, 83617, 83618, 83623, 83619, 84345, 84346, 85608, 85609, 85610, 85611);
INSERT INTO `conversation_template` (`Id`, `FirstLineId`, `TextureKitId`, `Flags`, `ScriptName`, `VerifiedBuild`) VALUES
(980026, 80026, 0, 0, '', 0),
(982187, 82187, 0, 0, '', 0),
(983620, 83620, 0, 0, '', 0),
(983621, 83621, 0, 0, '', 0),
(983622, 83622, 0, 0, '', 0),
(983623, 83623, 0, 0, '', 0),
(984345, 84345, 0, 0, '', 0),
(985608, 85608, 0, 0, '', 0),
(985609, 85609, 0, 0, '', 0),
(985611, 85611, 0, 0, '', 0);
INSERT INTO `conversation_line_template` (`Id`, `UiCameraID`, `ActorIdx`, `Flags`, `ChatType`, `VerifiedBuild`) VALUES
(80026, 119, 0, 0, 0, 0),
(80027, 130, 1, 0, 0, 0),
(91426, 0, 2, 0, 0, 0),
(91427, 0, 2, 0, 0, 0),
(82187, 130, 0, 0, 0, 0),
(82188, 119, 1, 0, 0, 0),
(85808, 130, 0, 0, 0, 0),
(83620, 84, 0, 0, 0, 0),
(83613, 84, 0, 0, 0, 0),
(83615, 84, 0, 0, 0, 0),
(83621, 0, 0, 0, 0, 0),
(83614, 0, 0, 0, 0, 0),
(83622, 119, 0, 0, 0, 0),
(83616, 119, 0, 0, 0, 0),
(83617, 119, 0, 0, 0, 0),
(83618, 119, 0, 0, 0, 0),
(83623, 120, 0, 0, 0, 0),
(83619, 120, 0, 0, 0, 0),
(84345, 119, 0, 0, 0, 0),
(84346, 90, 1, 0, 0, 0),
(85608, 0, 0, 0, 0, 0),
(85609, 130, 0, 0, 0, 0),
(85610, 130, 0, 0, 0, 0),
(85611, 130, 0, 0, 0, 0);
INSERT INTO `conversation_actors` (`ConversationId`, `ConversationActorId`, `ConversationActorGuid`, `Idx`, `CreatureId`, `CreatureDisplayInfoId`, `NoActorObject`, `ActivePlayerObject`, `VerifiedBuild`) VALUES
(980026, 0, 0, 0, 248348, 124777, 0, 0, 0),
(980026, 0, 0, 1, 246413, 141282, 0, 0, 0),
(980026, 0, 0, 2, 245186, 141202, 0, 0, 0),
(982187, 0, 0, 0, 251355, 141282, 0, 0, 0),
(982187, 0, 0, 1, 251851, 124777, 0, 0, 0),
(983620, 0, 0, 0, 248323, 104818, 0, 0, 0),
(983621, 0, 0, 0, 248326, 113673, 0, 0, 0),
(983622, 0, 0, 0, 248321, 116340, 0, 0, 0),
(983623, 0, 0, 0, 248322, 100600, 0, 0, 0),
(984345, 0, 0, 0, 248630, 131527, 0, 0, 0),
(984345, 0, 0, 1, 248631, 131524, 0, 0, 0),
(985608, 0, 0, 0, 239623, 17822, 0, 0, 0),
(985609, 0, 0, 0, 251355, 141282, 0, 0, 0),
(985611, 0, 0, 0, 251355, 141282, 0, 0, 0);
