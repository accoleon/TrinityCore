-- Quest 65793, Black Wagon Flight: Sabellian 190937 waits where the guides send the player and offers option 55381 "Let's get
-- moving." It credits 190854 and sends off a personal Inconspicuous Wagon 190935, which drives the road down to the
-- guide's end point and credits 191087 "Escort the wagon" there. Tarasek Snatchers 191049 fall on it twice and a Primal
-- Avalanche 190095 once. The option stays until the escort is credited, so a lost wagon can be sent again.
-- Creatures, option and credits are the client's and the guides'. The road is the navmesh path between the guides' two points; the
-- speed and the places of the three attacks are a reconstruction. The wagon cannot be killed and does not wait for the player.

DELETE FROM `creature` WHERE `guid`=99876020;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99876020, 190937, 2444, 13644, 1838, 1157, 203.1, 5.1, 120);

UPDATE `creature_template` SET `npcflag`=1, `AIName`='SmartAI' WHERE `entry`=190937;
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (190935, 191049, 190095);

DELETE FROM `creature_template_gossip` WHERE `CreatureID`=190937;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(190937, 9876014);

DELETE FROM `gossip_menu` WHERE `MenuID`=9876014;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(9876014, 68);

DELETE FROM `gossip_menu_option` WHERE `MenuID`=9876014;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`) VALUES
(9876014, 55381, 0, 'Let\'s get moving.');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=9876014;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(15, 9876014, 0, 0, 0, 47, 0, 65793, 8, 0, '', 'Sabellian: option 55381 while quest 65793 is incomplete');

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (190937, 190935, 191049, 190095);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param5`, `target_type`, `target_param1`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(190937, 0, 0, 1, 62, 9876014, 0, 33, 190854, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'On gossip option 55381 selected - credit 190854 to the invoker'),
(190937, 0, 1, 2, 61, 0, 0, 12, 190935, 3, 240000, 3, 7, 0, 0, 0, 0, 0, 'Linked - summon the wagon for the invoker'),
(190937, 0, 2, 0, 61, 0, 0, 72, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Linked - close gossip'),
(190935, 0, 0, 1, 54, 0, 0, 64, 1, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'On summoned - store the summoner'),
(190935, 0, 1, 9, 61, 0, 0, 53, 1, 987601400, 0, 0, 1, 0, 0, 0, 0, 0, 'Linked - drive the road'),
(190935, 0, 9, 0, 61, 0, 0, 48, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Linked - active: the wagon drives on when its player is far off'),
(190935, 0, 2, 3, 40, 4, 987601400, 12, 191049, 4, 60000, 0, 8, 0, 1843, 928, 161, 0, 'At node 4 - an attack on the wagon'),
(190935, 0, 3, 0, 61, 0, 0, 12, 191049, 4, 60000, 0, 8, 0, 1831, 928, 161, 0, 'At node 4 - an attack on the wagon'),
(190935, 0, 4, 5, 40, 13, 987601400, 12, 191049, 4, 60000, 0, 8, 0, 1880, 728, 92.5, 0, 'At node 13 - an attack on the wagon'),
(190935, 0, 5, 0, 61, 0, 0, 12, 191049, 4, 60000, 0, 8, 0, 1868, 728, 92.5, 0, 'At node 13 - an attack on the wagon'),
(190935, 0, 6, 0, 40, 15, 987601400, 12, 190095, 4, 60000, 0, 8, 0, 1826, 566, 88, 0, 'At node 15 - an attack on the wagon'),
(190935, 0, 7, 8, 58, 16, 987601400, 33, 191087, 0, 0, 0, 12, 1, 0, 0, 0, 0, 'At the end of the road - credit 191087 to the summoner'),
(190935, 0, 8, 0, 61, 0, 0, 41, 5000, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Linked - despawn'),
(191049, 0, 0, 1, 54, 0, 0, 2, 16, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'On summoned - hostile'),
(191049, 0, 1, 0, 61, 0, 0, 49, 0, 0, 0, 0, 21, 80, 0, 0, 0, 0, 'Linked - attack the closest player'),
(190095, 0, 0, 1, 54, 0, 0, 2, 16, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'On summoned - hostile'),
(190095, 0, 1, 0, 61, 0, 0, 49, 0, 0, 0, 0, 21, 80, 0, 0, 0, 0, 'Linked - attack the closest player');

DELETE FROM `waypoint_path` WHERE `PathId`=987601400;
INSERT INTO `waypoint_path` (`PathId`, `MoveType`, `Flags`, `Velocity`, `Comment`) VALUES
(987601400, 1, 0, 8, 'Inconspicuous Wagon 190935 - the road of Black Wagon Flight (65793)');

DELETE FROM `waypoint_path_node` WHERE `PathId`=987601400;
INSERT INTO `waypoint_path_node` (`PathId`, `NodeId`, `PositionX`, `PositionY`, `PositionZ`) VALUES
(987601400, 0, 1838, 1157, 203.1),
(987601400, 1, 1856, 1109.3, 200.6),
(987601400, 2, 1856, 1045.3, 188.5),
(987601400, 3, 1837.3, 950.1, 167.2),
(987601400, 4, 1837.1, 938.7, 164.5),
(987601400, 5, 1837.1, 920.5, 159.7),
(987601400, 6, 1837.3, 914.4, 157.6),
(987601400, 7, 1834.7, 910.4, 156),
(987601400, 8, 1833.6, 907.5, 154.1),
(987601400, 9, 1834.7, 904.3, 153),
(987601400, 10, 1837.6, 898.7, 150.9),
(987601400, 11, 1841.6, 870.1, 140.2),
(987601400, 12, 1856, 810.7, 120.8),
(987601400, 13, 1873.9, 738.1, 94.6),
(987601400, 14, 1873.6, 654.1, 87.4),
(987601400, 15, 1834.7, 576, 88),
(987601400, 16, 1817.5, 485, 87.2);
