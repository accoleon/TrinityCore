-- One Final Relic (86822), Due Recognition (86827), Disarm the Dark Horde (91842), Warriors Without a Warlord (86831) and A True
-- Horde of Dark Horde (86830): the talks with Alonsus Faol, the Dark Horde in the Molten Span of Blackrock Mountain, Warlord Grazla and
-- the troops in training around her hall.
-- Points: the guides' and the quests' (Faol, Grazla); the soldiers and the weapon racks stand on the navmesh inside the quests' area.
-- Estimates: their number, places and respawn times, and the way each faces. Faol's flight to Blackrock is not played.
UPDATE `creature_template` SET `faction`=35, `npcflag`=3, `AIName`='SmartAI' WHERE `entry`=240747;
UPDATE `creature_template` SET `npcflag`=1, `AIName`='SmartAI' WHERE `entry`=246863;
DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (240747, 246863);
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(240747, 10240747),
(246863, 10246863);
DELETE FROM `gossip_menu` WHERE `MenuID` IN (10240747, 10246863);
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(10240747, 16777215),
(10246863, 16777215);
DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (10240747, 10246863);
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionNpc`, `OptionText`, `Flags`) VALUES
(10240747, 132918, 0, 0, 'Let\'s fly to Blackrock.', 1),
(10246863, 138706, 0, 0, 'What are we here for?', 1);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup` IN (10240747, 10246863);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ConditionStringValue1`, `Comment`) VALUES
(15, 10240747, 0, 0, 0, 47, 0, 86822, 8, 0, 0, '', 'Alonsus Faol - option while the quest is in progress'),
(15, 10240747, 0, 0, 0, 48, 0, 460130, 0, 0, 0, '', 'Alonsus Faol - option while its objective is open'),
(15, 10246863, 0, 0, 0, 47, 0, 86822, 8, 0, 0, '', 'Alonsus Faol - option while the quest is in progress'),
(15, 10246863, 0, 0, 0, 48, 0, 460130, 0, 1, 0, '', 'Alonsus Faol - option while its objective is open'),
(15, 10246863, 0, 0, 0, 48, 0, 470219, 0, 0, 0, '', 'Alonsus Faol - option while its objective is open');
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (240747, 246863);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(240747, 0, 0, 1, 62, 10240747, 0, 0, 0, 0, 72, 0, 0, 7, 'Alonsus Faol - On option - Close gossip'),
(240747, 0, 1, 0, 61, 0, 0, 0, 0, 0, 33, 240747, 0, 7, 'Alonsus Faol - Linked - Credit'),
(246863, 0, 0, 1, 62, 10246863, 0, 0, 0, 0, 72, 0, 0, 7, 'Alonsus Faol - On option - Close gossip'),
(246863, 0, 1, 0, 61, 0, 0, 0, 0, 0, 33, 246863, 0, 7, 'Alonsus Faol - Linked - Credit');

DELETE FROM `creature` WHERE `guid` BETWEEN 99988035 AND 99988069;
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99988035, 237322, 0, -7557.1, -1212.7, 248.0, 0.00, 90, 4, 1),
(99988036, 237322, 0, -7562.3, -1015.8, 252.5, 1.70, 90, 4, 1),
(99988037, 237322, 0, -7511.3, -1163.8, 262.0, 3.40, 90, 4, 1),
(99988038, 237548, 0, -7579.6, -1030.2, 250.25, 5.10, 90, 4, 1),
(99988039, 237322, 0, -7519.9, -1034.6, 260.25, 0.52, 90, 4, 1),
(99988040, 237322, 0, -7490.4, -1073.6, 265.25, 2.22, 90, 4, 1),
(99988041, 237322, 0, -7625.8, -1217.2, 232, 3.92, 90, 4, 1),
(99988042, 237548, 0, -7581.0, -1222.9, 240.75, 5.62, 90, 4, 1),
(99988043, 237322, 0, -7584.3, -1008.8, 247.25, 1.04, 90, 4, 1),
(99988044, 237322, 0, -7489.6, -1128.4, 266.0, 2.74, 90, 4, 1),
(99988045, 237322, 0, -7612.3, -1016.0, 240.0, 4.44, 90, 4, 1),
(99988046, 237548, 0, -7546.5, -1031.8, 256.25, 6.14, 90, 4, 1),
(99988047, 237322, 0, -7486.1, -1105.9, 266.5, 1.56, 90, 4, 1),
(99988048, 237322, 0, -7649.9, -1027.0, 232, 3.26, 90, 4, 1),
(99988050, 248158, 0, -7732.4, -1745.7, 132.0, 0.00, 60, 4, 1),
(99988051, 248159, 0, -7704.6, -1624.5, 133.5, 1.70, 60, 4, 1),
(99988052, 248160, 0, -7756.3, -1489.0, 134.25, 3.40, 60, 4, 1),
(99988053, 248158, 0, -7797.1, -1701.0, 140.5, 5.10, 60, 4, 1),
(99988054, 248159, 0, -7726.4, -1716.9, 133.0, 0.52, 60, 4, 1),
(99988055, 248160, 0, -7776.2, -1538.2, 132.5, 2.22, 60, 4, 1),
(99988056, 248158, 0, -7696.6, -1653.6, 144.25, 3.92, 60, 4, 1),
(99988057, 248159, 0, -7741.2, -1582.1, 132.0, 5.62, 60, 4, 1),
(99988058, 248160, 0, -7812.4, -1583.3, 135.5, 1.04, 60, 4, 1),
(99988059, 248158, 0, -7732.2, -1627.5, 133.5, 2.74, 60, 4, 1),
(99988060, 248159, 0, -7781.9, -1630.4, 134.75, 4.44, 60, 4, 1),
(99988061, 248160, 0, -7774.1, -1699.4, 133.75, 6.14, 60, 4, 1),
(99988062, 248158, 0, -7759.6, -1644.2, 131.5, 1.56, 60, 4, 1),
(99988063, 248159, 0, -7798.7, -1525.1, 132.75, 3.26, 60, 4, 1),
(99988064, 248160, 0, -7710.4, -1568.1, 131.75, 4.96, 60, 4, 1),
(99988065, 248158, 0, -7702.3, -1693.6, 133.5, 0.38, 60, 4, 1),
(99988068, 246863, 0, -8000, -1517, 134.2, 3.1, 120, 0, 0),
(99988069, 242343, 0, -7700, -1444, 141.25, 3.1, 60, 5, 1);

-- Level scaling of these: the quests' (3088), in bots_2_data_lw_quest_item_creature_loot.sql.
UPDATE `creature_template` SET `faction`=40, `BaseAttackTime`=2000 WHERE `entry` IN (237322, 237548, 242343, 248158, 248159, 248160);

DELETE FROM `gameobject` WHERE `guid` BETWEEN 99936075 AND 99936099;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99936075, 570668, 0, -7507.7, -1049.5, 262.75, 0.00, 0.0000000, 1.0000000, 60, 255, 1),
(99936076, 570668, 0, -7510.2, -1072.4, 264.5, 1.30, 0.6051864, 0.7960838, 60, 255, 1),
(99936077, 570668, 0, -7489.9, -1147.0, 265.25, 2.60, 0.9635582, 0.2674988, 60, 255, 1),
(99936078, 570668, 0, -7518.4, -1181.5, 258.25, 0.80, 0.3894183, 0.9210610, 60, 255, 1),
(99936079, 570668, 0, -7595.4, -1017.2, 244.25, 2.10, 0.8674232, 0.4975710, 60, 255, 1),
(99936080, 570668, 0, -7503.9, -1087.9, 265.75, 0.30, 0.1494381, 0.9887711, 60, 255, 1),
(99936081, 570668, 0, -7503.5, -1184.2, 261.75, 1.60, 0.7173561, 0.6967067, 60, 255, 1),
(99936082, 570668, 0, -7593.6, -1223.4, 237.25, 2.90, 0.9927130, 0.1205028, 60, 255, 1),
(99936083, 570668, 0, -7637.9, -1018.5, 234.0, 1.10, 0.5226872, 0.8525245, 60, 255, 1),
(99936084, 570668, 0, -7497.7, -1171.2, 262.5, 2.40, 0.9320391, 0.3623578, 60, 255, 1),
(99936085, 570668, 0, -7535.8, -1026.8, 257.5, 0.60, 0.2955202, 0.9553365, 60, 255, 1),
(99936086, 570668, 0, -7489.4, -1090.2, 266.0, 1.90, 0.8134155, 0.5816831, 60, 255, 1);
