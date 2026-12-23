-- Mad to Measure: the five tailoring supplies in Solwin Brightstitch's shop and Gaari outside it.
-- Each supply is a friendly gossip creature whose gossip hello gives its own kill credit. The Bolt of Plush Velour
-- also gives the second fetch's credit; the quest's sequenced objectives take that one only after the Bolt of
-- Glittering Chiffon. Gaari is turned away through a gossip option shown while the quest is incomplete.
-- The option shows while the quest is in the log and incomplete.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=235100 AND `SourceEntry`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(15, 235100, 0, 0, 0, 47, 0, 91386, 8, 0, '', 'Gaari - show turn-away option while Mad to Measure is incomplete');

DELETE FROM `creature` WHERE `guid` IN (99817100, 99817101, 99817102, 99817103, 99817104);
INSERT INTO `creature` (`guid`, `id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99817100, 249852, 8754.77, -4698.1, 26.6031, 0.242061, 300),
(99817101, 249972, 8762.36, -4707.08, 25.2769, 5.78319, 300),
(99817102, 249969, 8746.74, -4701.1, 25.3528, 3.05207, 300),
(99817103, 249973, 8757.54, -4706.36, 26.3483, 2.68979, 300),
(99817104, 247647, 8744.25, -4702.88, 25.3109, 5.57926, 300);

UPDATE `creature_template` SET `faction`=35, `npcflag`=1, `AIName`='SmartAI' WHERE `entry` IN (247647, 249852, 249969, 249972, 249973);

DELETE FROM `creature_template_gossip` WHERE `CreatureID`=247647;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(247647, 235100);

DELETE FROM `gossip_menu` WHERE `MenuID`=235100;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(235100, 68);

DELETE FROM `gossip_menu_option` WHERE `MenuID`=235100;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`) VALUES
(235100, 135588, 0, 'Mr. Brightstitch isn\'t accepting more work right now.');

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (247647, 249852, 249969, 249972, 249973);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(247647, 0, 0, 1, 62, 235100, 33, 247647, 7, 'Gaari - On gossip option select - Kill credit to invoker'),
(247647, 0, 1, 0, 61, 0, 72, 0, 7, 'Gaari - On link - Close gossip'),
(249852, 0, 0, 0, 64, 0, 33, 249852, 7, 'Fabric Shears - On gossip hello - Kill credit to invoker'),
(249969, 0, 0, 0, 64, 0, 33, 249969, 7, 'Bolt of Glittering Chiffon - On gossip hello - Kill credit to invoker'),
(249972, 0, 0, 0, 64, 0, 33, 249972, 7, 'Bolt of Plush Velour - On gossip hello - Kill credit to invoker'),
(249972, 0, 1, 0, 64, 0, 33, 250210, 7, 'Bolt of Plush Velour - On gossip hello - Kill credit second fetch to invoker'),
(249973, 0, 0, 0, 64, 0, 33, 249973, 7, 'Box of Suramar Sequins - On gossip hello - Kill credit to invoker');
