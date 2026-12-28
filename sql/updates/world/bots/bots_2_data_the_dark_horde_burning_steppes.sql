-- The Burning Steppes quests of Arator's journey. None Left Standing (86824): Dark Horde Banners, each with the bunny that Throw Torch
-- (1227633, the quest's Torch 239130) picks and that credits the thrower. Faithful Servant, Faithless Cause (86825) and Nagosh the
-- Scarred (86826): Mar'kag and Nagosh on their patrols, level range of the quests. Unstoppable Force (91726): the gossip options of
-- Kurdran Wildhammer and Arator. Points: Wowhead (Mar'kag, Nagosh), the RestedXP and Zygor guides (banners); menus and options:
-- the sniffed gossip of build 66431. Health and the patrol's stops are estimates; the two have no abilities yet.

DELETE FROM `creature` WHERE `guid` IN (99412030, 99412031, 99412032, 99412033, 99412034, 99412035, 99412036, 99412040, 99412041);
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99412030, 241635, 0, -8018, -1584.2, 133.86, 0, 60),
(99412031, 241635, 0, -8050.3, -1624.9, 134.89, 0, 60),
(99412032, 241635, 0, -8083.1, -1741.2, 133.52, 0, 60),
(99412033, 241635, 0, -8069, -1912.3, 134.36, 0, 60),
(99412034, 241635, 0, -8142.9, -1704.6, 136.93, 0, 60),
(99412035, 241635, 0, -8143.1, -1568.8, 135.03, 0, 60),
(99412036, 241635, 0, -8089.6, -1648.5, 133.69, 0, 60),
(99412040, 245718, 0, -8115.2, -1422.8, 134.5, 4.7, 120),
(99412041, 245719, 0, -7522.6, -1190.2, 256.61, 3.9, 120);

UPDATE `creature` SET `MovementType`=2 WHERE `guid` IN (99412040, 99412041);
DELETE FROM `creature_addon` WHERE `guid` IN (99412040, 99412041);
INSERT INTO `creature_addon` (`guid`, `PathId`) VALUES
(99412040, 994120400),
(99412041, 994120410);

DELETE FROM `waypoint_path` WHERE `PathId` IN (994120400, 994120410);
INSERT INTO `waypoint_path` (`PathId`, `MoveType`, `Flags`, `Comment`) VALUES
(994120400, 0, 2, 'Mar\'kag - Patrol'),
(994120410, 0, 2, 'Nagosh the Scarred - Patrol');

DELETE FROM `waypoint_path_node` WHERE `PathId` IN (994120400, 994120410);
INSERT INTO `waypoint_path_node` (`PathId`, `NodeId`, `PositionX`, `PositionY`, `PositionZ`, `Delay`) VALUES
(994120400, 0, -8115.2, -1422.8, 134.5, 3000),
(994120400, 1, -8106.8, -1435.4, 131.43, 0),
(994120400, 2, -8115.2, -1460.6, 133.62, 0),
(994120400, 3, -8129.9, -1473.3, 132.79, 0),
(994120400, 4, -8144.6, -1514.2, 133.66, 0),
(994120400, 5, -8140.4, -1523.7, 134.63, 0),
(994120400, 6, -8123.6, -1571, 133.84, 0),
(994120400, 7, -8131, -1645, 133.15, 3000),
(994120410, 0, -7522.6, -1190.2, 256.61, 3000),
(994120410, 1, -7538.3, -1203.7, 252.72, 0),
(994120410, 2, -7544.9, -1214.4, 250.59, 0),
(994120410, 3, -7564.4, -1215.8, 245.84, 0),
(994120410, 4, -7578.6, -1220.1, 241.58, 0),
(994120410, 5, -7589.1, -1223, 238.6, 0),
(994120410, 6, -7608.6, -1227.2, 233.95, 3000);

UPDATE `creature_template` SET `faction`=40 WHERE `entry` IN (245718, 245719);
UPDATE `creature_template` SET `AIName`='SmartAI', `flags_extra`=128 WHERE `entry`=241635;
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (237268, 237508, 248250);

DELETE FROM `gameobject` WHERE `guid` IN (99412000, 99412001, 99412002, 99412003, 99412004, 99412005, 99412006);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99412000, 527621, 0, -8018, -1584.2, 132.86, 0, 1, 60, 255, 1),
(99412001, 527621, 0, -8050.3, -1624.9, 133.89, 0, 1, 60, 255, 1),
(99412002, 527621, 0, -8083.1, -1741.2, 132.52, 0, 1, 60, 255, 1),
(99412003, 527621, 0, -8069, -1912.3, 133.36, 0, 1, 60, 255, 1),
(99412004, 527621, 0, -8142.9, -1704.6, 135.93, 0, 1, 60, 255, 1),
(99412005, 527621, 0, -8143.1, -1568.8, 134.03, 0, 1, 60, 255, 1),
(99412006, 527621, 0, -8089.6, -1648.5, 132.69, 0, 1, 60, 255, 1);

DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (237268, 237508, 248250);
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(237268, 39910),
(237508, 38837),
(248250, 39910);

DELETE FROM `gossip_menu` WHERE `MenuID` IN (38837, 39910);
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(38837, 16777215),
(39910, 16777215);

DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (38837, 39910);
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`, `Flags`) VALUES
(38837, 136312, 0, '<Ask Arator how he is doing.>', 1),
(39910, 134709, 0, 'What happened?', 1);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup` IN (38837, 39910);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry`=1227633;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(15, 38837, 0, 0, 0, 47, 0, 91726, 8, 0, '', 'Arator - option while 91726 is in progress'),
(15, 38837, 0, 0, 0, 48, 0, 464342, 0, 0, '', 'Arator - option until its objective is done'),
(15, 38837, 0, 0, 0, 48, 0, 463312, 0, 1, '', 'Arator - option once Kurdran is asked'),
(15, 39910, 0, 0, 0, 47, 0, 91726, 8, 0, '', 'Kurdran Wildhammer - option while 91726 is in progress'),
(15, 39910, 0, 0, 0, 48, 0, 463312, 0, 0, '', 'Kurdran Wildhammer - option until its objective is done'),
(13, 1, 1227633, 0, 0, 51, 0, 5, 241635, 0, '', 'Throw Torch lands at the bunny of a Dark Horde Banner');

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (237268, 237508, 241635, 248250);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_param1`, `target_param2`, `comment`) VALUES
(237268, 0, 0, 1, 62, 39910, 0, 72, 0, 0, 7, 0, 0, 'Kurdran Wildhammer - On Gossip Select - Close Gossip'),
(237268, 0, 1, 0, 61, 0, 0, 33, 248269, 0, 7, 0, 0, 'Kurdran Wildhammer - Linked - Credit Kurdran Asked'),
(237508, 0, 0, 1, 62, 38837, 0, 72, 0, 0, 7, 0, 0, 'Arator - On Gossip Select - Close Gossip'),
(237508, 0, 1, 0, 61, 0, 0, 33, 250238, 0, 7, 0, 0, 'Arator - Linked - Credit Arator Checked On'),
(241635, 0, 0, 1, 8, 1227633, 0, 33, 241635, 0, 7, 0, 0, 'Dark Horde Banner Bunny - On Spellhit Throw Torch - Credit Banner Burned'),
(241635, 0, 1, 2, 61, 0, 0, 41, 3000, 60, 20, 527621, 5, 'Dark Horde Banner Bunny - Linked - Despawn And Respawn The Banner'),
(241635, 0, 2, 0, 61, 0, 0, 41, 3000, 60, 1, 0, 0, 'Dark Horde Banner Bunny - Linked - Despawn And Respawn'),
(248250, 0, 0, 1, 62, 39910, 0, 72, 0, 0, 7, 0, 0, 'Kurdran Wildhammer - On Gossip Select - Close Gossip'),
(248250, 0, 1, 0, 61, 0, 0, 33, 248269, 0, 7, 0, 0, 'Kurdran Wildhammer - Linked - Credit Kurdran Asked');
