-- Murder Row: Harbored Secrets: the dockmaster on the ship deck.
-- He stands friendly with a gossip option shown while the quest is incomplete. Picking it gives the speaking credit,
-- turns him hostile and starts his attack on the player; his loot carries the quest item. A respawn or a return home
-- after combat makes him friendly with his gossip flag again. Every player needs a kill of their own, hence the short
-- respawn time. He takes the content tuning of the quest itself, so he stands at the level of the players on it.
-- The option shows while the quest is in the log and incomplete.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=235938 AND `SourceEntry`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(15, 235938, 0, 0, 0, 47, 0, 90821, 8, 0, '', 'Tarelin - show shipment option while Murder Row: Harbored Secrets is incomplete');

DELETE FROM `creature` WHERE `guid`=99838000;
INSERT INTO `creature` (`guid`, `id`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99838000, 244474, 1, 9276, -4284.93, 5.03669, 2.97984, 15);

UPDATE `creature_template` SET `faction`=35, `npcflag`=1, `AIName`='SmartAI' WHERE `entry`=244474;

DELETE FROM `creature_template_difficulty` WHERE `Entry`=244474;
INSERT INTO `creature_template_difficulty` (`Entry`, `DifficultyID`, `ContentTuningID`, `HealthScalingExpansion`, `HealthModifier`, `CreatureDifficultyID`, `TypeFlags`, `LootID`) VALUES
(244474, 0, 3085, 11, 5, 323819, 2147483720, 244474);

DELETE FROM `creature_template_gossip` WHERE `CreatureID`=244474;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(244474, 235938);

DELETE FROM `creature_text` WHERE `CreatureID`=244474;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Probability`, `BroadcastTextId`, `comment`) VALUES
(244474, 0, 0, 'You really think I\'m that witless? Zaen would cut my throat!', 12, 100, 291693, 'Tarelin - shipment option picked');

DELETE FROM `gossip_menu` WHERE `MenuID`=235938;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(235938, 68);

DELETE FROM `gossip_menu_option` WHERE `MenuID`=235938;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`) VALUES
(235938, 134044, 0, 'I\'m picking up a shipment for Zaen.');

DELETE FROM `smart_scripts` WHERE `entryorguid`=244474 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(244474, 0, 0, 1, 62, 235938, 72, 0, 7, 'Tarelin - On gossip option select - Close gossip'),
(244474, 0, 1, 2, 61, 0, 33, 245289, 7, 'Tarelin - On link - Kill credit to invoker'),
(244474, 0, 2, 3, 61, 0, 1, 0, 7, 'Tarelin - On link - Say line'),
(244474, 0, 3, 4, 61, 0, 83, 1, 1, 'Tarelin - On link - Remove gossip flag'),
(244474, 0, 4, 5, 61, 0, 2, 14, 1, 'Tarelin - On link - Set hostile faction'),
(244474, 0, 5, 0, 61, 0, 49, 0, 7, 'Tarelin - On link - Attack invoker'),
(244474, 0, 6, 7, 25, 0, 2, 0, 1, 'Tarelin - On reset - Restore faction'),
(244474, 0, 7, 0, 61, 0, 81, 1, 1, 'Tarelin - On link - Set gossip flag');
