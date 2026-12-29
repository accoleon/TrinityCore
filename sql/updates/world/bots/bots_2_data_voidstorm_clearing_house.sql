-- Clearing House (91606): Trelus the Grafter (247811) on top of the Voidscar Arena, and the gossip option (138233) of Vidious and Ziadan
-- that tells them the player is ready (credit 259115) once Trelus is slain.
-- Points: quest_poi_points. Ground z: the navmesh floor. The option's id and text: Zygor. Estimates: the facing, the respawn.

DELETE FROM `creature` WHERE `guid` BETWEEN 99988380 AND 99988380;
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99988380, 247811, 2771, 5192, -446, -14.69, 3.14, 75, 0, 0);

UPDATE `creature_template` SET `faction`=14, `BaseAttackTime`=2000 WHERE `entry` IN (247811);
UPDATE `creature_template_difficulty` SET `ContentTuningID`=3321 WHERE `Entry` IN (247811) AND `DifficultyID`=0;
UPDATE `creature_template` SET `npcflag`=3 WHERE `entry` IN (256885, 256901);

DELETE FROM `gossip_menu` WHERE `MenuID` IN (10256885, 10256901);
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(10256885, 16777215),
(10256901, 16777215);

DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (256885, 256901);
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(256885, 10256885),
(256901, 10256901);

DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (10256885, 10256901);
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionNpc`, `OptionText`, `Flags`, `ActionMenuID`) VALUES
(10256885, 138233, 0, 0, '<Tell them you are ready to deliver the final blow to slay Atroxus.>', 1, 0),
(10256901, 138233, 0, 0, '<Tell them you are ready to deliver the final blow to slay Atroxus.>', 1, 0);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup` IN (10256885, 10256901);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ConditionStringValue1`, `Comment`) VALUES
(15, 10256885, 0, 0, 0, 47, 0, 91606, 8, 0, 0, '', 'Vidious - option while Clearing House is in progress'),
(15, 10256885, 0, 0, 0, 48, 0, 467887, 0, 1, 0, '', 'Vidious - option once Trelus is slain'),
(15, 10256885, 0, 0, 0, 48, 0, 469421, 0, 0, 0, '', 'Vidious - option until it is told'),
(15, 10256901, 0, 0, 0, 47, 0, 91606, 8, 0, 0, '', 'Ziadan - option while Clearing House is in progress'),
(15, 10256901, 0, 0, 0, 48, 0, 467887, 0, 1, 0, '', 'Ziadan - option once Trelus is slain'),
(15, 10256901, 0, 0, 0, 48, 0, 469421, 0, 0, 0, '', 'Ziadan - option until it is told');

UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (256885, 256901);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (256885, 256901);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `target_type`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(256885, 0, 0, 1, 62, 0, 10256885, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Vidious - On gossip option 0 - Close gossip'),
(256885, 0, 1, 0, 61, 0, 0, 0, 0, 0, 0, 134, 1279061, 2, 0, 0, 0, 7, 0, 0, 0, 0, 'Vidious - Linked - Kill Credit (DNT), credit 259115'),
(256901, 0, 0, 1, 62, 0, 10256901, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Ziadan - On gossip option 0 - Close gossip'),
(256901, 0, 1, 0, 61, 0, 0, 0, 0, 0, 0, 134, 1279061, 2, 0, 0, 0, 7, 0, 0, 0, 0, 'Ziadan - Linked - Kill Credit (DNT), credit 259115');
