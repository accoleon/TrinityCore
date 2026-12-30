-- Captured Information (90551) and Interrogation (90552), Eversong Woods. 90551: the Isolated Shadecaster (245455) stands alone on the way to Hollow Grove
-- and its defeat is the capture; whoever then comes to Hollow Grove has brought it there: the cultist does not walk along.
-- 90552: the captive (246414, in the Shadecaster's model) answers three options, each one part of the quest's bar; the abilities of the
-- player's own interrogation bar are not given.
-- Places: the guides' points, heights from the navmesh. Estimates: the options' texts, the respawn, the 12 yd at the grove.

UPDATE `creature_template` SET `faction`=14 WHERE `entry`=245455;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=6413 WHERE `Entry`=245455;
UPDATE `creature_template` SET `unit_flags`=33554944, `flags_extra`=128, `AIName`='SmartAI' WHERE `entry`=245596;
UPDATE `creature_template` SET `unit_flags`=768, `npcflag`=1, `AIName`='SmartAI' WHERE `entry`=246414;
UPDATE `creature_template_model` SET `CreatureDisplayID`=130619 WHERE `CreatureID`=246414 AND `Idx`=0;

DELETE FROM `creature` WHERE `guid` IN (99998030, 99998031, 99998032);
INSERT INTO `creature` (`guid`, `id`, `map`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99998030, 245455, 0, 0, 5814, -3826, 16.8, 2.6, 20, 0, 0),
(99998031, 245596, 0, 0, 5635.7, -3770.8, 24, 0, 60, 0, 0),
(99998032, 246414, 0, 0, 5627.5, -3768.9, 24, 0, 60, 0, 0);

DELETE FROM `creature_template_gossip` WHERE `CreatureID`=246414;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(246414, 10246414);
DELETE FROM `gossip_menu` WHERE `MenuID`=10246414;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(10246414, 16777215);
DELETE FROM `gossip_menu_option` WHERE `MenuID`=10246414;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`) VALUES
(10246414, 102464140, 0, 'Persuade the captive.'),
(10246414, 102464141, 1, 'Threaten the captive.'),
(10246414, 102464142, 2, 'Punch the captive.');

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (245596, 246414);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`, `target_type`, `target_param1`, `comment`) VALUES
(245596, 0, 0, 0, 60, 1000, 1000, 1000, 1000, 33, 245596, 18, 12, 'Hollow Grove - Every 1 s, players within 12 yd - Quest Credit'),
(246414, 0, 0, 1, 62, 10246414, 0, 0, 0, 33, 248647, 7, 0, 'Captive - Persuaded - Quest Credit'),
(246414, 0, 1, 0, 61, 0, 0, 0, 0, 72, 0, 7, 0, 'Captive - Persuaded - Close Gossip'),
(246414, 0, 2, 3, 62, 10246414, 1, 0, 0, 33, 248645, 7, 0, 'Captive - Threatened - Quest Credit'),
(246414, 0, 3, 0, 61, 0, 0, 0, 0, 72, 0, 7, 0, 'Captive - Threatened - Close Gossip'),
(246414, 0, 4, 5, 62, 10246414, 2, 0, 0, 33, 248639, 7, 0, 'Captive - Punched - Quest Credit'),
(246414, 0, 5, 0, 61, 0, 0, 0, 0, 72, 0, 7, 0, 'Captive - Punched - Close Gossip');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=10246414;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(15, 10246414, 0, 0, 0, 47, 0, 90552, 8, 0, 0, 'Captive - while the quest needs the answers'),
(15, 10246414, 1, 0, 0, 47, 0, 90552, 8, 0, 0, 'Captive - while the quest needs the answers'),
(15, 10246414, 2, 0, 0, 47, 0, 90552, 8, 0, 0, 'Captive - while the quest needs the answers');
