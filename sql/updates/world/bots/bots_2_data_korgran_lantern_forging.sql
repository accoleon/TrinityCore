-- The lantern forging at the Isle of Dorn forge. Korgran offers the gossip option that starts it while the quest is
-- incomplete and not yet started: picking it gives the talk kill credit and Korgran asks for a material. The two
-- material objects carry one script that credits the forging once the player has handed over both.
-- A goober that neither despawns nor takes damage immunity into account has no respawn delay, which ends its
-- per-player used state on the next update: Data11 (noDamageImmune) keeps the spawn's respawn time as that delay.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=216169 AND `SourceEntry`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(15, 216169, 0, 0, 0, 47, 0, 79336, 8, 0, '', 'Lantern forging - quest incomplete'),
(15, 216169, 0, 0, 0, 48, 0, 446091, 0, 0, '', 'Lantern forging - not yet started');

UPDATE `creature_template` SET `faction`=35, `npcflag`=3, `AIName`='SmartAI' WHERE `entry`=216169;

DELETE FROM `creature_template_gossip` WHERE `CreatureID`=216169;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(216169, 216169);

DELETE FROM `creature_text` WHERE `CreatureID`=216169;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Probability`, `BroadcastTextId`, `comment`) VALUES
(216169, 0, 0, 'Would you toss me some of that ore, please?', 12, 100, 254863, 'Korgran - asks for the ore'),
(216169, 1, 0, 'Would you please hand me a charged core?', 12, 100, 254864, 'Korgran - asks for the charged core');

UPDATE `gameobject_template` SET `Data11`=1, `ScriptName`='go_isle_of_dorn_forging_material' WHERE `entry` IN (421719, 421720);

DELETE FROM `gossip_menu` WHERE `MenuID`=216169;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(216169, 68);

DELETE FROM `gossip_menu_option` WHERE `MenuID`=216169;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`) VALUES
(216169, 120605, 0, 'I am ready to begin!');

DELETE FROM `smart_scripts` WHERE `entryorguid`=216169 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(216169, 0, 0, 1, 62, 216169, 33, 208282, 7, 'Korgran - On gossip option select - Kill credit to invoker'),
(216169, 0, 1, 2, 61, 0, 72, 0, 7, 'Korgran - On link - Close gossip'),
(216169, 0, 2, 0, 61, 0, 1, 0, 7, 'Korgran - On link - Ask for the ore');
