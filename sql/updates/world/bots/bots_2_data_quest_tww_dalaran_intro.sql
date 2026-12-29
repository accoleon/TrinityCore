-- The War Within introduction: A Poor Reception (78714), Azeroth's Voice (78715), Painful Lessons (78716, the way back), Strengthen the
-- Wards (78718), Citizens of Dalaran (78719), Meet the Team (78721).
-- 78714: the Titan Translocator under Silithus credits its use and brings the player to the Chamber of Heart (map 2698); a player with
-- one of the chamber's quests is brought back in.
-- 78718: each ward answers the quest item's channel. 78719: a resident at each of the three places of the guides, once per player.
-- No object leads between Dalaran's streets and the Chamber of the Guardian, where these quests start and end: a portal stands at each end.
-- Estimates: displays of the Chamber Console and the portals, places of the portals, places of the wards and residents within the guides' points, and the
-- residents taking a click where retail gives each place its own small task.

DELETE FROM `gameobject_template` WHERE `entry` IN (441051, 9121441, 9121442, 9121443);
INSERT INTO `gameobject_template` (`entry`, `type`, `displayId`, `name`, `size`, `Data0`, `Data1`, `Data3`, `AIName`) VALUES
(441051, 10, 50366, 'Chamber Console', 0.881817, 93, 78715, 3000, ''),
(9121441, 10, 8111, 'Portal to Dalaran', 1, 0, 0, 0, 'SmartGameObjectAI'),
(9121442, 10, 8111, 'Portal to the City of Dalaran', 1, 0, 0, 0, 'SmartGameObjectAI'),
(9121443, 10, 8111, 'Portal to the Chamber of the Guardian', 1, 0, 0, 0, 'SmartGameObjectAI');

UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (214667, 219673, 220018);
UPDATE `creature_template` SET `faction`=35 WHERE `entry`=214667;
UPDATE `creature_template` SET `faction`=35, `npcflag`=1 WHERE `entry` IN (219673, 220018);
UPDATE `creature_template` SET `faction`=35, `npcflag`=2 WHERE `entry` IN (214665, 214669);
UPDATE `gameobject_template` SET `AIName`='SmartGameObjectAI' WHERE `entry`=325722;

DELETE FROM `creature` WHERE `guid` BETWEEN 99991400 AND 99991413;
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99991400, 213624, 2698, -8358, 1755, 314.9, 0, 30, 0, 0),
(99991401, 213625, 2698, -8339, 1757, 314.8, 3.1, 30, 0, 0),
(99991402, 214667, 1220, -713, 4453, 733, 0, 20, 0, 0),
(99991403, 214667, 1220, -852, 4619, 749.4, 0, 20, 0, 0),
(99991404, 214667, 1220, -979, 4503, 735, 0, 20, 0, 0),
(99991405, 214667, 1220, -921, 4373, 740.3, 0, 20, 0, 0),
(99991406, 220527, 1220, -776, 4440, 737.9, 0, 60, 0, 0),
(99991407, 219673, 1220, -774.5, 4440, 737.9, 3, 30, 0, 0),
(99991408, 220530, 1220, -773, 4522, 732.5, 0, 60, 0, 0),
(99991409, 219673, 1220, -771.5, 4522, 732.5, 3, 30, 0, 0),
(99991410, 220533, 1220, -921, 4429, 736.1, 0, 60, 0, 0),
(99991411, 219673, 1220, -919.5, 4429, 736.1, 3, 30, 0, 0),
(99991412, 214665, 1220, -801.5, 4437.8, 598.65, 2.4, 300, 0, 0),
(99991413, 214669, 1220, -830, 4463, 588.85, 3.1, 300, 0, 0);

DELETE FROM `gameobject` WHERE `guid` BETWEEN 99939320 AND 99939326;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99939320, 325722, 1, -7077, 1231, -113.1, 0, 0.0, 1.0, 10, 255, 1),
(99939321, 441051, 2698, -8357, 1729, 314.64, 0, 0.0, 1.0, 10, 255, 1),
(99939322, 441051, 2698, -8382, 1754, 314.64, 0, 0.0, 1.0, 10, 255, 1),
(99939323, 441051, 2698, -8357, 1779, 314.68, 0, 0.0, 1.0, 10, 255, 1),
(99939324, 9121441, 2698, -8339, 1741, 314.87, 1.6, 0.71735609, 0.69670671, 10, 255, 1),
(99939325, 9121442, 1220, -835, 4470, 588.85, 0, 0.0, 1.0, 10, 255, 1),
(99939326, 9121443, 1220, -846, 4470, 735.9, 0, 0.0, 1.0, 10, 255, 1);

DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (220018);
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(220018, 10220018);

DELETE FROM `gossip_menu` WHERE `MenuID` IN (10220018);
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES
(10220018, 16777215, 0);

DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (10220018);
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`, `Flags`, `ActionMenuID`) VALUES
(10220018, 121860, 0, 'Brann wanted me to check in on you.', 1, 0);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (214667, 219673, 220018);
DELETE FROM `smart_scripts` WHERE `source_type`=1 AND `entryorguid` IN (325722, 9121441, 9121442, 9121443);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(325722, 1, 0, 0, 64, 0, 0, 0, 0, 0, 33, 220578, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Titan Translocator - On gossip hello - Quest Credit'),
(325722, 1, 1, 0, 64, 0, 0, 0, 0, 0, 62, 2698, 0, 0, 0, 0, 0, 7, 0, 0, 0, -8350, 1757, 314.9, 3.3, 'Titan Translocator - On gossip hello - Teleport to the Chamber of Heart'),
(9121441, 1, 0, 0, 64, 0, 0, 0, 0, 0, 33, 220579, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Portal to Dalaran - On gossip hello - Quest Credit'),
(9121441, 1, 1, 0, 64, 0, 0, 0, 0, 0, 62, 1220, 0, 0, 0, 0, 0, 7, 0, 0, 0, -839, 4463, 589, 2.4, 'Portal to Dalaran - On gossip hello - Teleport to Dalaran'),
(9121442, 1, 0, 0, 64, 0, 0, 0, 0, 0, 62, 1220, 0, 0, 0, 0, 0, 7, 0, 0, 0, -851, 4474, 735.9, 2.4, 'Portal to the City of Dalaran - On gossip hello - Teleport to the city'),
(9121443, 1, 0, 0, 64, 0, 0, 0, 0, 0, 62, 1220, 0, 0, 0, 0, 0, 7, 0, 0, 0, -839, 4463, 589, 2.4, 'Portal to the Chamber of the Guardian - On gossip hello - Teleport to the Chamber of the Guardian'),
(214667, 0, 0, 1, 8, 445549, 0, 0, 0, 0, 33, 214667, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Ward of Dalaran - On Spellhit \'Tuning\' - Quest Credit'),
(214667, 0, 1, 0, 61, 0, 0, 0, 0, 0, 41, 1500, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 'Ward of Dalaran - On Spellhit \'Tuning\' - Despawn'),
(219673, 0, 0, 1, 64, 0, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Citizen of Dalaran - On gossip hello - Close Gossip'),
(219673, 0, 1, 2, 61, 0, 0, 0, 0, 0, 33, 214666, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Citizen of Dalaran - On gossip hello - Quest Credit'),
(219673, 0, 2, 0, 61, 0, 0, 0, 0, 0, 33, 220527, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Citizen of Dalaran - On gossip hello - Quest Credit'),
(219673, 0, 3, 4, 64, 0, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Citizen of Dalaran - On gossip hello - Close Gossip'),
(219673, 0, 4, 5, 61, 0, 0, 0, 0, 0, 33, 214666, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Citizen of Dalaran - On gossip hello - Quest Credit'),
(219673, 0, 5, 0, 61, 0, 0, 0, 0, 0, 33, 220530, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Citizen of Dalaran - On gossip hello - Quest Credit'),
(219673, 0, 6, 7, 64, 0, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Citizen of Dalaran - On gossip hello - Close Gossip'),
(219673, 0, 7, 8, 61, 0, 0, 0, 0, 0, 33, 214666, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Citizen of Dalaran - On gossip hello - Quest Credit'),
(219673, 0, 8, 0, 61, 0, 0, 0, 0, 0, 33, 220533, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Citizen of Dalaran - On gossip hello - Quest Credit'),
(220018, 0, 0, 1, 62, 10220018, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Elise Starseeker - On option 0 selected - Close Gossip'),
(220018, 0, 1, 0, 61, 0, 0, 0, 0, 0, 33, 214670, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Elise Starseeker - On option 0 selected - Quest Credit');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceId`=0 AND `SourceEntry` IN (214667, 219673, 220018);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceId`=1 AND `SourceEntry` IN (325722, 9121441, 9121442, 9121443);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup` IN (10220018);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry` IN (445549);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(22, 1, 325722, 1, 0, 9, 0, 78714, 0, 0, 0, 'Titan Translocator - On gossip hello - Quest Credit'),
(22, 1, 325722, 1, 0, 48, 0, 448176, 0, 0, 0, 'Titan Translocator - On gossip hello - Quest Credit'),
(22, 2, 325722, 1, 0, 47, 0, 78714, 10, 0, 0, 'Titan Translocator - On gossip hello - Teleport to the Chamber of Heart'),
(22, 2, 325722, 1, 1, 47, 0, 78715, 10, 0, 0, 'Titan Translocator - On gossip hello - Teleport to the Chamber of Heart'),
(22, 2, 325722, 1, 2, 47, 0, 78716, 10, 0, 0, 'Titan Translocator - On gossip hello - Teleport to the Chamber of Heart'),
(22, 1, 9121441, 1, 0, 9, 0, 78716, 0, 0, 0, 'Portal to Dalaran - On gossip hello - Quest Credit'),
(22, 1, 9121441, 1, 0, 48, 0, 448177, 0, 0, 0, 'Portal to Dalaran - On gossip hello - Quest Credit'),
(22, 1, 214667, 0, 0, 47, 0, 78718, 8, 0, 0, 'Ward of Dalaran - On Spellhit \'Tuning\' - Quest Credit'),
(13, 1, 445549, 0, 0, 31, 0, 3, 214667, 0, 0, 'Strengthen the Wards - Ward of Dalaran'),
(22, 1, 219673, 0, 0, 47, 0, 78719, 8, 0, 0, 'Citizen of Dalaran - On gossip hello - Close Gossip'),
(22, 1, 219673, 0, 0, 48, 0, 448163, 0, 0, 0, 'Citizen of Dalaran - On gossip hello - Close Gossip'),
(22, 1, 219673, 0, 0, 29, 1, 220527, 10, 0, 0, 'Citizen of Dalaran - On gossip hello - Close Gossip'),
(22, 4, 219673, 0, 0, 47, 0, 78719, 8, 0, 0, 'Citizen of Dalaran - On gossip hello - Close Gossip'),
(22, 4, 219673, 0, 0, 48, 0, 448164, 0, 0, 0, 'Citizen of Dalaran - On gossip hello - Close Gossip'),
(22, 4, 219673, 0, 0, 29, 1, 220530, 10, 0, 0, 'Citizen of Dalaran - On gossip hello - Close Gossip'),
(22, 7, 219673, 0, 0, 47, 0, 78719, 8, 0, 0, 'Citizen of Dalaran - On gossip hello - Close Gossip'),
(22, 7, 219673, 0, 0, 48, 0, 448166, 0, 0, 0, 'Citizen of Dalaran - On gossip hello - Close Gossip'),
(22, 7, 219673, 0, 0, 29, 1, 220533, 10, 0, 0, 'Citizen of Dalaran - On gossip hello - Close Gossip'),
(15, 10220018, 0, 0, 0, 47, 0, 78721, 8, 0, 0, 'Brann wanted me to check in on you.'),
(15, 10220018, 0, 0, 0, 48, 0, 445394, 0, 0, 0, 'Brann wanted me to check in on you.');

-- Archmage Drenden and Brann take back the quests the guides name them for, beside Khadgar.
DELETE FROM `creature_questender` WHERE (`id`, `quest`) IN ((214665, 78718), (214669, 78721));
INSERT INTO `creature_questender` (`id`, `quest`) VALUES
(214665, 78718),
(214669, 78721);
