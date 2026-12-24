-- Scarlet Power (86842), Light Miswielded (86843), Light Repurposed (86844) and Infusion of Hope (92136): Arator at Light's Hope, the way through the Scarlet
-- Monastery, the Scarlet Crusade of the Scarlet Halls (map 2857) and the dialogue. The order of the lines and the places of the
-- fights are those of a retail video; the texts and their chains are the client's ConversationLine rows. A conversation id is the
-- id of its first line + 900000: the client data holds no conversation ids for these lines.

-- Arator at Light's Hope and Alonsus Faol inside the Monastery. Arator stands there from the end of Relics of Paladins Past to the
-- end of Scarlet Power, and the Arator at the entrance of the Scarlet Halls gives way to the companion once Light Miswielded or Light Repurposed is taken (estimate).
DELETE FROM `creature` WHERE `guid` BETWEEN 99402100 AND 99402140;
INSERT INTO `creature` (`guid`, `id`, `map`, `spawnDifficulties`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99402139, 241255, 0, '0', 2263.20, -5265.80, 80.50, 0.6, 120, 0, 0),
(99402140, 240714, 0, '0', 2874.76, -821.90, 160.33, 1.6, 120, 0, 0),
(99402100, 237783, 2857, '0', 1097.30, 465.00, 2.97, 3.14, 45, 8, 1),
(99402101, 237772, 2857, '0', 1071.70, 486.40, 2.84, 4.57, 45, 0, 0),
(99402102, 237772, 2857, '0', 1069.10, 482.00, 2.84, 0.31, 45, 0, 0),
(99402103, 237772, 2857, '0', 1075.50, 480.70, 2.84, 2.30, 45, 0, 0),
(99402104, 237772, 2857, '0', 1105.50, 469.00, 3.08, 3.6, 45, 0, 0),
(99402105, 237772, 2857, '0', 1105.50, 461.00, 3.09, 2.7, 45, 0, 0),
(99402106, 237772, 2857, '0', 1123.00, 468.50, 2.84, 4.2, 45, 0, 0),
(99402107, 237772, 2857, '0', 1125.00, 462.00, 2.84, 1.2, 45, 0, 0),
(99402108, 237772, 2857, '0', 1113.00, 465.50, 2.91, 3.14, 45, 0, 0),
(99402109, 237801, 2857, '0', 1138.00, 446.00, 3.38, 3.14, 45, 4, 1),
(99402110, 237782, 2857, '0', 1172.00, 447.00, 13.05, 3.3, 45, 0, 0),
(99402111, 237801, 2857, '0', 1172.00, 440.50, 13.05, 3.0, 45, 0, 0),
(99402112, 237801, 2857, '0', 1177.00, 444.00, 12.82, 3.14, 45, 0, 0),
(99402113, 237801, 2857, '0', 1190.00, 455.00, 10.34, 3.8, 45, 0, 0),
(99402114, 237801, 2857, '0', 1200.00, 428.00, 8.35, 2.4, 45, 0, 0),
(99402115, 237801, 2857, '0', 1222.00, 455.00, 6.44, 2.2, 45, 0, 0),
(99402116, 237801, 2857, '0', 1215.00, 432.00, 3.87, 0.8, 45, 0, 0),
(99402117, 237803, 2857, '0', 1207.00, 444.00, 1.24, 3.14, 60, 0, 0),
(99402118, 237801, 2857, '0', 1167.40, 468.00, 13.06, 4.71, 45, 0, 0),
(99402119, 237802, 2857, '0', 1167.40, 482.00, 12.97, 4.71, 45, 0, 0),
(99402120, 237801, 2857, '0', 1167.30, 497.00, 12.97, 4.71, 45, 0, 0),
(99402121, 237802, 2857, '0', 1177.00, 506.00, 13.40, 3.14, 45, 0, 0),
(99402122, 237801, 2857, '0', 1180.00, 509.00, 12.97, 3.4, 45, 0, 0),
(99402123, 237782, 2857, '0', 1152.20, 506.00, 14.01, 0.75, 45, 0, 0),
(99402124, 237802, 2857, '0', 1155.00, 510.00, 13.69, 5.3, 45, 0, 0),
(99402125, 237782, 2857, '0', 1187.00, 539.00, 12.99, 4.71, 45, 0, 0),
(99402126, 237782, 2857, '0', 1191.00, 539.00, 12.99, 4.71, 45, 0, 0),
(99402127, 237782, 2857, '0', 1186.00, 544.00, 12.99, 4.71, 45, 0, 0),
(99402128, 237782, 2857, '0', 1192.00, 544.00, 12.99, 4.71, 45, 0, 0),
(99402129, 237802, 2857, '0', 1203.00, 549.60, 12.99, 3.14, 45, 0, 0),
(99402130, 237782, 2857, '0', 1222.00, 556.00, 13.19, 3.14, 45, 0, 0),
(99402131, 237802, 2857, '0', 1222.00, 542.00, 13.23, 3.14, 45, 0, 0),
(99402132, 237802, 2857, '0', 1236.00, 552.00, 12.99, 3.14, 45, 0, 0),
(99402133, 237801, 2857, '0', 1244.00, 547.00, 12.99, 3.14, 45, 0, 0),
(99402134, 238033, 2857, '0', 1299.00, 549.70, 12.99, 3.14, 60, 0, 0);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 32 AND `SourceGroup` = 5 AND `SourceEntry` IN (241255, 241311);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionValue1`, `ConditionValue2`, `NegativeCondition`, `Comment`) VALUES
(32, 5, 241255, 0, 47, 86841, 64, 0, 'Arator at Light''s Hope visible if Relics of Paladins Past is rewarded'),
(32, 5, 241255, 0, 47, 86842, 64, 1, 'Arator at Light''s Hope visible if Scarlet Power is not rewarded'),
(32, 5, 241311, 0, 47, 86843, 74, 1, 'Arator at the entrance visible if Light Miswielded is not taken'),
(32, 5, 241311, 0, 47, 86844, 74, 1, 'Arator at the entrance visible if Light Repurposed is not taken');

-- "Stay awhile and listen": the option of Arator's gossip starts the talk and gives the optional credit.
UPDATE `creature_template` SET `npcflag` = `npcflag` | 1, `AIName` = 'SmartAI' WHERE `entry` = 241255;
DELETE FROM `npc_text` WHERE `ID` = 924125500;
INSERT INTO `npc_text` (`ID`, `Probability0`, `BroadcastTextID0`) VALUES (924125500, 1, 302519);
DELETE FROM `gossip_menu` WHERE `MenuID` = 924125500;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES (924125500, 924125500);
DELETE FROM `gossip_menu_option` WHERE `MenuID` = 924125500;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionNpc`, `OptionText`, `Flags`) VALUES
(924125500, 924125500, 0, 0, '<Stay awhile and listen.>', 1);
DELETE FROM `creature_template_gossip` WHERE `CreatureID` = 241255;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES (241255, 924125500);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 15 AND `SourceGroup` = 924125500;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionValue1`, `ConditionValue2`, `NegativeCondition`, `Comment`) VALUES
(15, 924125500, 0, 0, 47, 86842, 10, 0, 'Arator - Gossip option if Scarlet Power is in progress or complete');

-- Credits by place: the entrance of the Monastery and Faol before the portal. The radii are estimates.
DELETE FROM `areatrigger` WHERE `SpawnId` IN (99880013, 99880014, 99880015);
DELETE FROM `areatrigger_create_properties` WHERE `Id` IN (99880013, 99880014, 99880015) AND `IsCustom` = 1;
DELETE FROM `areatrigger_template` WHERE `Id` IN (99880013, 99880014, 99880015) AND `IsCustom` = 1;
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`, `Flags`, `ActionSetId`, `ActionSetFlags`, `VerifiedBuild`) VALUES
(99880013, 1, 0, 0, 0, 0),
(99880014, 1, 0, 0, 0, 0),
(99880015, 1, 0, 0, 0, 0);
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Flags`, `AnimId`, `Shape`, `ShapeData0`, `ShapeData1`, `ScriptName`) VALUES
(99880013, 1, 99880013, 1, 0, -1, 0, 14, 14, 'SmartAreaTriggerAI'),
(99880014, 1, 99880014, 1, 0, -1, 0, 14, 14, 'SmartAreaTriggerAI');
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Flags`, `AnimId`, `Shape`, `ShapeData0`, `ShapeData1`, `ShapeData2`, `ShapeData3`, `ShapeData4`, `ShapeData5`, `ScriptName`) VALUES
(99880015, 1, 99880015, 1, 0, -1, 1, 3, 5.6, 7.5, 3, 5.6, 7.5, 'SmartAreaTriggerAI');
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `SpawnDifficulties`, `PosX`, `PosY`, `PosZ`, `Orientation`, `ScriptName`, `Comment`) VALUES
(99880013, 99880013, 1, 0, '0', 2843.00, -693.00, 139.33, 0, 'SmartAreaTriggerAI', 'Scarlet Power - entrance of the Scarlet Monastery'),
(99880014, 99880014, 1, 0, '0', 2874.76, -821.90, 160.33, 0, 'SmartAreaTriggerAI', 'Scarlet Power - Alonsus Faol inside the Monastery'),
(99880015, 99880015, 1, 0, '0', 2864.82, -823.42, 160.33, 0.43, 'SmartAreaTriggerAI', 'Scarlet Power - portal to the Scarlet Halls');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND `SourceEntry` = 99880015 AND `SourceId` = 12;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionValue1`, `ConditionValue2`, `NegativeCondition`, `Comment`) VALUES
(22, 2, 99880015, 12, 0, 47, 86842, 10, 0, 'Portal leads to map 2857 if Scarlet Power is in progress or complete'),
(22, 2, 99880015, 12, 1, 47, 86842, 64, 0, 'Portal leads to map 2857 if Scarlet Power is rewarded'),
(22, 2, 99880015, 12, 1, 47, 92136, 64, 1, 'Portal leads to map 2857 if Infusion of Hope is not rewarded');

-- The portal: a player of these quests is credited and led to map 2857 by the areatrigger above, and the script of the client's
-- trigger keeps that player out of the dungeon; everybody else goes to the dungeon.
DELETE FROM `areatrigger_scripts` WHERE `entry` = 614;
INSERT INTO `areatrigger_scripts` (`entry`, `ScriptName`) VALUES (614, 'at_scarlet_halls_entrance');

-- Factions are estimates; the initiates are neutral on Wowhead. The level band is that of the quests.
UPDATE `creature_template` SET `faction` = 67, `AIName` = 'SmartAI' WHERE `entry` IN (237801, 237802, 237782, 237783, 238033);
UPDATE `creature_template` SET `faction` = 7, `AIName` = 'SmartAI' WHERE `entry` = 237772;
UPDATE `creature_template` SET `faction` = 67, `AIName` = '', `ScriptName` = 'npc_champion_aelyse' WHERE `entry` = 237803;
UPDATE `creature_template` SET `ScriptName` = 'npc_arator_scarlet_halls' WHERE `entry` = 241390;
UPDATE `creature_template_difficulty` SET `ContentTuningID` = 3088 WHERE `Entry` IN (237801, 237802, 237782, 237772, 241390) AND `ContentTuningID` IN (0, 2718);

-- The barks are read from a retail video; the chance to say one is an estimate.
DELETE FROM `creature_text` WHERE `CreatureID` IN (237801, 237802, 237782);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `comment`) VALUES
(237801, 0, 0, 'You should fear the Light!', 12, 0, 100, 'Scarlet Footman - aggro'),
(237801, 0, 1, 'An outsider, here?', 12, 0, 100, 'Scarlet Footman - aggro'),
(237801, 0, 2, 'You will be purged!', 12, 0, 100, 'Scarlet Footman - aggro'),
(237801, 0, 3, 'Foul heretic!', 12, 0, 100, 'Scarlet Footman - aggro'),
(237801, 1, 0, 'The Light... failed?', 12, 0, 100, 'Scarlet Footman - death'),
(237801, 1, 1, 'How could...', 12, 0, 100, 'Scarlet Footman - death'),
(237802, 0, 0, 'You should fear the Light!', 12, 0, 100, 'Scarlet Cleric - aggro'),
(237802, 0, 1, 'An outsider, here?', 12, 0, 100, 'Scarlet Cleric - aggro'),
(237802, 0, 2, 'You will be purged!', 12, 0, 100, 'Scarlet Cleric - aggro'),
(237802, 0, 3, 'Foul heretic!', 12, 0, 100, 'Scarlet Cleric - aggro'),
(237802, 1, 0, 'The Light... failed?', 12, 0, 100, 'Scarlet Cleric - death'),
(237802, 1, 1, 'How could...', 12, 0, 100, 'Scarlet Cleric - death'),
(237782, 0, 0, 'You should fear the Light!', 12, 0, 100, 'Scarlet Mage - aggro'),
(237782, 0, 1, 'An outsider, here?', 12, 0, 100, 'Scarlet Mage - aggro'),
(237782, 0, 2, 'You will be purged!', 12, 0, 100, 'Scarlet Mage - aggro'),
(237782, 0, 3, 'Foul heretic!', 12, 0, 100, 'Scarlet Mage - aggro'),
(237782, 1, 0, 'The Light... failed?', 12, 0, 100, 'Scarlet Mage - death'),
(237782, 1, 1, 'How could...', 12, 0, 100, 'Scarlet Mage - death');

-- Abilities are those Wowhead lists for each creature; the timers are estimates.
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (241255, 237801, 237802, 237782, 237772, 237783, 238033) AND `source_type` = 0;
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (99880013, 99880014, 99880015) AND `source_type` = 12;
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (86842, 86843) AND `source_type` = 5;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_param1`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(241255, 0, 0, 1, 62, 0, 100, 0, 924125500, 0, 0, 0, 143, 984678, 0, 7, 0, 0, 0, 0, 0, 'Arator - On gossip option selected - Create conversation'),
(241255, 0, 1, 2, 61, 0, 100, 0, 0, 0, 0, 0, 33, 253953, 0, 7, 0, 0, 0, 0, 0, 'Arator - Linked - Credit'),
(241255, 0, 2, 0, 61, 0, 100, 0, 0, 0, 0, 0, 72, 0, 0, 7, 0, 0, 0, 0, 0, 'Arator - Linked - Close gossip'),
(237801, 0, 0, 0, 4, 0, 40, 0, 0, 0, 0, 0, 1, 0, 0, 1, 0, 0, 0, 0, 0, 'Scarlet Footman - On aggro - Say line'),
(237801, 0, 1, 0, 6, 0, 40, 0, 0, 0, 0, 0, 1, 1, 0, 1, 0, 0, 0, 0, 0, 'Scarlet Footman - On death - Say line'),
(237802, 0, 0, 0, 4, 0, 40, 0, 0, 0, 0, 0, 1, 0, 0, 1, 0, 0, 0, 0, 0, 'Scarlet Cleric - On aggro - Say line'),
(237802, 0, 1, 0, 6, 0, 40, 0, 0, 0, 0, 0, 1, 1, 0, 1, 0, 0, 0, 0, 0, 'Scarlet Cleric - On death - Say line'),
(237782, 0, 0, 0, 4, 0, 40, 0, 0, 0, 0, 0, 1, 0, 0, 1, 0, 0, 0, 0, 0, 'Scarlet Mage - On aggro - Say line'),
(237782, 0, 1, 0, 6, 0, 40, 0, 0, 0, 0, 0, 1, 1, 0, 1, 0, 0, 0, 0, 0, 'Scarlet Mage - On death - Say line'),
(237801, 0, 2, 0, 0, 0, 100, 0, 4000, 7000, 12000, 16000, 11, 1258201, 0, 2, 0, 0, 0, 0, 0, 'Scarlet Footman - In combat - Cast Thunder Clap'),
(237802, 0, 2, 0, 0, 0, 100, 0, 0, 1000, 4000, 5000, 11, 1240745, 0, 2, 0, 0, 0, 0, 0, 'Scarlet Cleric - In combat - Cast Holy Smite'),
(237802, 0, 3, 0, 0, 0, 100, 0, 7000, 10000, 18000, 24000, 11, 1239762, 0, 2, 0, 0, 0, 0, 0, 'Scarlet Cleric - In combat - Cast Subjugation'),
(237802, 0, 4, 0, 2, 0, 100, 0, 0, 50, 12000, 15000, 11, 38209, 0, 1, 0, 0, 0, 0, 0, 'Scarlet Cleric - Below half health - Cast Heal on self'),
(237782, 0, 2, 0, 0, 0, 100, 0, 0, 1000, 4000, 5000, 11, 194545, 0, 2, 0, 0, 0, 0, 0, 'Scarlet Mage - In combat - Cast Fireball'),
(237782, 0, 3, 0, 0, 0, 100, 0, 9000, 15000, 20000, 28000, 11, 446789, 0, 2, 0, 0, 0, 0, 0, 'Scarlet Mage - In combat - Cast Flamestrike'),
(237772, 0, 0, 0, 0, 0, 100, 0, 4000, 7000, 12000, 16000, 11, 114184, 0, 2, 0, 0, 0, 0, 0, 'Scarlet Initiate - In combat - Cast Beatdown'),
(237783, 0, 0, 0, 0, 0, 100, 0, 3000, 5000, 8000, 11000, 11, 1257723, 0, 2, 0, 0, 0, 0, 0, 'Instructor Meyer - In combat - Cast Brutal Swing'),
(237783, 0, 1, 0, 0, 0, 100, 0, 7000, 10000, 14000, 18000, 11, 1257675, 0, 2, 0, 0, 0, 0, 0, 'Instructor Meyer - In combat - Cast Holy Nova'),
(238033, 0, 0, 0, 0, 0, 100, 0, 4000, 6000, 16000, 20000, 11, 1258853, 0, 2, 0, 0, 0, 0, 0, 'Abbot Benthar - In combat - Cast Smite Torrent'),
(238033, 0, 1, 0, 0, 0, 100, 0, 10000, 12000, 14000, 18000, 11, 1257675, 0, 2, 0, 0, 0, 0, 0, 'Abbot Benthar - In combat - Cast Holy Nova'),
(237783, 0, 2, 0, 4, 0, 100, 0, 0, 0, 0, 0, 143, 982529, 0, 18, 40, 0, 0, 0, 0, 'Instructor Meyer - On aggro - Create conversation'),
(237783, 0, 3, 0, 6, 0, 100, 0, 0, 0, 0, 0, 143, 982530, 0, 27, 0, 0, 0, 0, 0, 'Instructor Meyer - On death - Create conversation'),
(238033, 0, 2, 0, 4, 0, 100, 0, 0, 0, 0, 0, 143, 982539, 0, 18, 40, 0, 0, 0, 0, 'Abbot Benthar - On aggro - Create conversation'),
(238033, 0, 3, 0, 6, 0, 100, 0, 0, 0, 0, 0, 143, 982540, 0, 27, 0, 0, 0, 0, 0, 'Abbot Benthar - On death - Create conversation'),
(99880013, 12, 0, 0, 46, 0, 100, 0, 0, 0, 0, 0, 33, 242627, 0, 7, 0, 0, 0, 0, 0, 'Scarlet Power, entrance of the Monastery - On unit enter - Credit'),
(99880014, 12, 0, 0, 46, 0, 100, 0, 0, 0, 0, 0, 134, 1226959, 0, 7, 0, 0, 0, 0, 0, 'Scarlet Power, Alonsus Faol - On unit enter - Invoker casts the credit spell'),
(99880015, 12, 0, 0, 46, 0, 100, 0, 0, 0, 0, 0, 33, 248044, 0, 7, 0, 0, 0, 0, 0, 'Scarlet Power, portal - On unit enter - Credit'),
(99880015, 12, 1, 0, 46, 0, 100, 0, 0, 0, 0, 0, 62, 2857, 0, 7, 0, 1067.8, 509.6, 2.95, 5, 'Scarlet Power, portal - On unit enter - Teleport to the Scarlet Halls'),
(86842, 5, 0, 0, 47, 0, 100, 0, 0, 0, 0, 0, 143, 979884, 0, 7, 0, 0, 0, 0, 0, 'Scarlet Power - On accepted - Create conversation'),
(86843, 5, 0, 0, 47, 0, 100, 0, 0, 0, 0, 0, 143, 979906, 0, 7, 0, 0, 0, 0, 0, 'Light Miswielded - On accepted - Create conversation');

-- The dialogue. A line without a broadcast text is a pause.
DELETE FROM `conversation_template` WHERE `Id` IN (979884, 979888, 984678, 979906, 982529, 982530, 982152, 982532, 982531, 982151, 982539, 982540, 991425);
DELETE FROM `conversation_actors` WHERE `ConversationId` IN (979884, 979888, 984678, 979906, 982529, 982530, 982152, 982532, 982531, 982151, 982539, 982540, 991425);
DELETE FROM `conversation_line_template` WHERE `Id` IN (79884, 79885, 79888, 79889, 84678, 84679, 84680, 84681, 84682, 84683, 84684, 84828, 84829, 84830, 85786, 84831, 84832, 79906, 82942, 79907, 82529, 82530, 82152, 79973, 82532, 82531, 82947, 82151, 79975, 82539, 82540, 91425, 82938);
INSERT INTO `conversation_template` (`Id`,`FirstLineId`,`TextureKitId`,`Flags`,`ScriptName`,`VerifiedBuild`) VALUES
(979884,79884,0,0,'',0),
(979888,79888,0,0,'',0),
(984678,84678,0,0,'',0),
(979906,79906,0,0,'',0),
(982529,82529,0,0,'',0),
(982530,82530,0,0,'',0),
(982152,82152,0,0,'',0),
(982532,82532,0,0,'',0),
(982531,82531,0,0,'',0),
(982151,82151,0,0,'',0),
(982539,82539,0,0,'',0),
(982540,82540,0,0,'',0),
(991425,91425,0,0,'',0);
INSERT INTO `conversation_line_template` (`Id`,`UiCameraID`,`ActorIdx`,`Flags`,`ChatType`,`VerifiedBuild`) VALUES
(79884,0,0,0,0,0),
(79885,0,1,0,0,0),
(79888,0,0,0,0,0),
(79889,0,0,0,0,0),
(84678,0,0,0,0,0),
(84679,0,0,0,0,0),
(84680,0,1,0,0,0),
(84681,0,1,0,0,0),
(84682,0,1,0,0,0),
(84683,0,0,0,0,0),
(84684,0,1,0,0,0),
(84828,0,1,0,0,0),
(84829,0,0,0,0,0),
(84830,0,1,0,0,0),
(85786,0,1,0,0,0),
(84831,0,1,0,0,0),
(84832,0,1,0,0,0),
(79906,0,0,0,0,0),
(82942,0,0,0,0,0),
(79907,0,1,0,0,0),
(82529,0,0,0,0,0),
(82530,0,0,0,0,0),
(82152,0,0,0,0,0),
(79973,0,0,0,0,0),
(82532,0,0,0,0,0),
(82531,0,0,0,0,0),
(82947,0,1,0,0,0),
(82151,0,0,0,0,0),
(79975,0,0,0,0,0),
(82539,0,0,0,0,0),
(82540,0,0,0,0,0),
(91425,0,0,0,0,0),
(82938,0,1,0,0,0);
INSERT INTO `conversation_actors` (`ConversationId`,`ConversationActorId`,`ConversationActorGuid`,`Idx`,`CreatureId`,`CreatureDisplayInfoId`,`NoActorObject`,`ActivePlayerObject`,`VerifiedBuild`) VALUES
(979884,0,0,0,241255,124777,0,0,0),
(979884,0,0,1,237601,141282,0,0,0),
(979888,0,0,0,237601,141282,0,0,0),
(984678,0,0,0,241255,124777,0,0,0),
(984678,0,0,1,237601,141282,0,0,0),
(979906,0,0,0,241255,124777,0,0,0),
(979906,0,0,1,237601,141282,0,0,0),
(982529,0,0,0,237783,126294,0,0,0),
(982530,0,0,0,237783,126294,0,0,0),
(982152,0,0,0,241255,124777,0,0,0),
(982532,0,0,0,237803,126303,0,0,0),
(982531,0,0,0,237803,126303,0,0,0),
(982531,0,0,1,241255,124777,0,0,0),
(982151,0,0,0,241255,124777,0,0,0),
(982539,0,0,0,238033,126315,0,0,0),
(982540,0,0,0,238033,126315,0,0,0),
(991425,0,0,0,241255,124777,0,0,0),
(991425,0,0,1,237601,141282,0,0,0);
DELETE FROM `quest_objectives_completion_effect` WHERE `ObjectiveID` IN (459962, 459459, 459458, 459460);
INSERT INTO `quest_objectives_completion_effect` (`ObjectiveID`,`ConversationID`,`UpdatePhaseShift`,`UpdateZoneAuras`) VALUES
(459962,979888,0,0),
(459459,982152,0,0),
(459458,982151,0,0),
(459460,991425,0,0);

-- Both quests of the Scarlet Halls follow Scarlet Power, and Infusion of Hope follows both of them.
INSERT IGNORE INTO `quest_template_addon` (`ID`) VALUES (86843), (86844), (92136);
UPDATE `quest_template_addon` SET `ScriptName` = 'SmartQuest' WHERE `ID` = 86843;
UPDATE `quest_template_addon` SET `PrevQuestID` = 86842, `NextQuestID` = 92136, `ExclusiveGroup` = -86843 WHERE `ID` IN (86843, 86844);
UPDATE `quest_template_addon` SET `ScriptName` = 'SmartQuest' WHERE `ID` = 92136;

-- Infusion of Hope: Arator and Faol talk when it is accepted.
DELETE FROM `smart_scripts` WHERE `entryorguid` = 92136 AND `source_type` = 5;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_param1`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(92136, 5, 0, 0, 47, 0, 100, 0, 0, 0, 0, 0, 143, 984940, 0, 7, 0, 0, 0, 0, 0, 'Infusion of Hope - On accepted - Create conversation');
DELETE FROM `conversation_template` WHERE `Id` = 984940;
INSERT INTO `conversation_template` (`Id`,`FirstLineId`,`TextureKitId`,`Flags`,`ScriptName`,`VerifiedBuild`) VALUES
(984940,84940,0,0,'',0);
DELETE FROM `conversation_line_template` WHERE `Id` IN (84940, 84941);
INSERT INTO `conversation_line_template` (`Id`,`UiCameraID`,`ActorIdx`,`Flags`,`ChatType`,`VerifiedBuild`) VALUES
(84940,0,0,0,0,0),
(84941,0,1,0,0,0);
DELETE FROM `conversation_actors` WHERE `ConversationId` = 984940;
INSERT INTO `conversation_actors` (`ConversationId`,`ConversationActorId`,`ConversationActorGuid`,`Idx`,`CreatureId`,`CreatureDisplayInfoId`,`NoActorObject`,`ActivePlayerObject`,`VerifiedBuild`) VALUES
(984940,0,0,0,241255,124777,0,0,0),
(984940,0,0,1,237601,141282,0,0,0);

-- Faol's gossip option opens the portal; its text and option are those of a retail video, the option id that of the guides.
UPDATE `creature_template` SET `faction` = 35, `npcflag` = 3, `ScriptName` = 'npc_alonsus_faol_scarlet_halls' WHERE `entry` = 237602;
DELETE FROM `npc_text` WHERE `ID` = 924286353;
INSERT INTO `npc_text` (`ID`, `Probability0`, `BroadcastTextID0`) VALUES (924286353, 1, 286353);
DELETE FROM `gossip_menu` WHERE `MenuID` = 924286353;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES (924286353, 924286353);
DELETE FROM `gossip_menu_option` WHERE `MenuID` = 924286353;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionNpc`, `OptionText`, `Flags`) VALUES
(924286353, 132903, 0, 0, '<Tell Alonsus you are ready to return to Silvermoon.>', 1);
DELETE FROM `creature_template_gossip` WHERE `CreatureID` = 237602;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES (237602, 924286353);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 15 AND `SourceGroup` = 924286353;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(15, 924286353, 0, 0, 47, 92136, 8, 0, 0, 'Faol - Gossip option if Infusion of Hope is in progress'),
(15, 924286353, 0, 0, 48, 464270, 0, 0, 0, 'Faol - Gossip option if the portal is not yet open');

-- The portal (Borrowed Portal) credits the way to Silvermoon and leads beside Faol there. A player sees it once it has been
-- opened for that player and until the quest is rewarded. The landing spot is an estimate.
DELETE FROM `gameobject` WHERE `guid` = 99402100;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `spawnDifficulties`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99402100, 554586, 2857, '0', 1257.00, 541.40, 12.82, 4.71, 0, 0, 0.7071068, -0.7071068, 120, 255, 1);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 32 AND `SourceGroup` = 8 AND `SourceEntry` = 554586;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(32, 8, 554586, 0, 48, 464270, 0, 1, 0, 'Borrowed Portal visible once it is opened for the player');
DELETE FROM `spell_target_position` WHERE `ID` = 1250422;
INSERT INTO `spell_target_position` (`ID`, `EffectIndex`, `OrderIndex`, `MapID`, `PositionX`, `PositionY`, `PositionZ`, `Orientation`) VALUES
(1250422, 0, 0, 0, 10775.90, -4613.20, 35.40, 4.16);
