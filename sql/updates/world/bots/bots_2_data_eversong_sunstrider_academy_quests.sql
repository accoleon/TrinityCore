-- Sunstrider Isle: the chain of the fiendish book, the training spars and the duel with the prodigy.
-- The books' item comes from flying codices and sedated spellbooks; each follower is asked to spar through gossip
-- and yields the credit at the health floor; the prodigy waits on top of the tower and returns quickly for the next
-- player. Spawns sit in phase 0.
-- Factions: the codices are neutral and attackable, the followers friendly until the spar (a neutral creature can be
-- attacked without being asked, and its death would credit the objective), the prodigy hostile.
-- The content level range matches the quests'; health and damage modifiers stay.
-- The quest givers stand at their own points.
-- The sedated spellbook: a chest whose loot is the quest item.
-- The spar option of the followers.
-- The option shows while the quest is in the log and incomplete.
-- A spar: the follower turns hostile and attacks the player who asked, cannot drop below the floor, and at the floor
-- credits that player once and resets; full health keeps the floor event from firing again on the way home. An evade
-- ends the hostility.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=57100 AND `SourceEntry`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(15, 57100, 0, 0, 0, 47, 0, 86998, 8, 0, '', 'Sunstrider followers - show the spar option while the training quest is incomplete');

DELETE FROM `creature` WHERE `guid` IN (99482343, 99482344, 99898100, 99898101, 99898102, 99898103, 99898104, 99898105, 99898106, 99898107, 99898108, 99898109, 99898110, 99898111, 99898112, 99898113, 99898114, 99898115, 99898116, 99898117);
INSERT INTO `creature` (`guid`, `id`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99482343, 237904, 1, 8987.34, -3374.75, 48.3755, 5.01204, 300, 0, 0),
(99482344, 237905, 1, 8993.26, -3480.99, 82.7478, 2.15485, 300, 0, 0),
(99898100, 237890, 1, 8963.85, -3440.24, 35.0545, 5.67759, 300, 0, 0),
(99898101, 238112, 1, 9028.35, -3489.8, 34.3645, 6.17443, 300, 0, 0),
(99898102, 238113, 1, 9014.27, -3425.68, 55.3539, 0.585956, 300, 0, 0),
(99898103, 238112, 1, 9043.65, -3435.67, 55.2683, 3.03857, 300, 0, 0),
(99898104, 237890, 1, 9035.05, -3431.59, 55.9025, 3.40226, 300, 0, 0),
(99898105, 238113, 1, 9026.35, -3449.44, 55.2845, 6.00037, 300, 0, 0),
(99898106, 237890, 1, 8992.62, -3474.15, 63.6325, 4.28362, 300, 0, 0),
(99898107, 238112, 1, 8979.14, -3485.95, 63.2042, 1.0986, 300, 0, 0),
(99898108, 238113, 1, 8959.71, -3472.53, 66.6302, 1.1151, 300, 0, 0),
(99898109, 237890, 1, 8929.66, -3488.18, 62.5347, 3.48272, 300, 0, 0),
(99898110, 238112, 1, 8933.52, -3468.08, 62.4831, 2.20972, 300, 0, 0),
(99898111, 237912, 0, 9011.8, -3447.91, 174.759, 4.78457, 60, 0, 0),
(99898112, 237885, 0, 9083, -3471.4, 33.57, 3.14, 120, 2, 1),
(99898113, 237885, 0, 9059.8, -3471.4, 33.55, 0, 120, 2, 1),
(99898114, 237885, 0, 9080, -3478.5, 33.53, 1.57, 120, 2, 1),
(99898115, 237885, 0, 8984.5, -3433.8, 35.06, 5.23, 120, 2, 1),
(99898116, 237885, 0, 8982, -3542, 30.05, 1.57, 120, 2, 1),
(99898117, 237885, 0, 8921.7, -3546.8, 44.35, 1.57, 120, 2, 1);

UPDATE `creature_template` SET `faction`=7 WHERE `entry`=237885;
UPDATE `creature_template` SET `faction`=35, `npcflag`=1, `AIName`='SmartAI' WHERE `entry` IN (237890, 238112, 238113);
UPDATE `creature_template` SET `faction`=14 WHERE `entry`=237912;

DELETE FROM `creature_template_difficulty` WHERE `Entry` IN (237885, 237890, 237912, 238112, 238113);
INSERT INTO `creature_template_difficulty` (`Entry`, `DifficultyID`, `ContentTuningID`, `HealthScalingExpansion`, `HealthModifier`, `CreatureDifficultyID`, `TypeFlags`, `LootID`) VALUES
(237885, 0, 3085, 11, 1, 316828, 0, 237885),
(237890, 0, 3085, 11, 1, 316835, 268435456, 0),
(237912, 0, 3085, 11, 2.5, 316858, 2147483720, 0),
(238112, 0, 3085, 11, 1, 317079, 268435456, 0),
(238113, 0, 3085, 11, 1, 317080, 268435456, 0);

DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (237890, 238112, 238113);
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(237890, 57100),
(238112, 57100),
(238113, 57100);

DELETE FROM `gameobject` WHERE `guid` IN (99898100, 99898101, 99898102, 99898103, 99898104, 99898105, 99898106, 99898107, 99898108, 99898109, 99898110, 99898111, 99898112, 99898113, 99898114, 99898115, 99898116);
INSERT INTO `gameobject` (`guid`, `id`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99898100, 516363, 9061.98, -3470.19, 33.5411, 2.66483, -0.971721, -0.236132, 300, 255, 1),
(99898101, 516363, 9079.94, -3474.28, 33.5692, 6.01239, -0.134986, 0.990848, 300, 255, 1),
(99898102, 516363, 9099.78, -3465.23, 38.4285, 0.126262, -0.0630892, -0.998008, 300, 255, 1),
(99898103, 516363, 9023.05, -3429.68, 56.2155, 3.4573, -0.987567, 0.157197, 300, 255, 1),
(99898104, 516363, 9032.28, -3438.69, 56.3189, 2.97391, -0.996488, -0.0837412, 300, 255, 1),
(99898105, 516363, 9005.28, -3479.27, 64.2948, 5.64528, -0.31357, 0.949565, 300, 255, 1),
(99898106, 516363, 8997.14, -3477.38, 63.9846, 3.88285, -0.9321, 0.362201, 300, 255, 1),
(99898107, 516363, 8987.25, -3474.43, 63.9718, 3.67995, -0.963989, 0.265942, 300, 255, 1),
(99898108, 516363, 8979.2, -3483.89, 64.2693, 2.8267, -0.987631, -0.156795, 300, 255, 1),
(99898109, 516363, 8938.22, -3487.02, 63.6025, 3.50353, -0.98367, 0.179982, 300, 255, 1),
(99898110, 516363, 8932.45, -3465.46, 63.5618, 2.56585, -0.958851, -0.283912, 300, 255, 1),
(99898111, 516363, 8924.38, -3538.14, 45.4256, 5.91767, -0.181742, 0.983346, 300, 255, 1),
(99898112, 516363, 8991.47, -3478.2, 83.3607, 5.91964, -0.180775, 0.983525, 300, 255, 1),
(99898113, 516363, 8981.51, -3475.89, 83.8606, 3.93221, -0.922877, 0.385095, 300, 255, 1),
(99898114, 516363, 9019.09, -3522.96, 90.8239, 5.21787, -0.507825, 0.86146, 300, 255, 1),
(99898115, 516363, 8938.08, -3519.84, 104.788, 2.86073, -0.990156, -0.13997, 300, 255, 1),
(99898116, 516363, 8945.33, -3512.48, 104.218, 1.56472, -0.704954, -0.709253, 300, 255, 1);

DELETE FROM `gameobject_loot_template` WHERE `Entry`=516363;
INSERT INTO `gameobject_loot_template` (`Entry`, `ItemType`, `Item`, `QuestRequired`) VALUES
(516363, 0, 235808, 1);

UPDATE `gameobject_template` SET `Data1`=516363, `Data2`=0 WHERE `entry`=516363;

DELETE FROM `gossip_menu` WHERE `MenuID`=57100;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(57100, 1);

DELETE FROM `gossip_menu_option` WHERE `MenuID`=57100;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`) VALUES
(57100, 132313, 0, '<Explain situation and ask to spar.>');

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (237890, 238112, 238113);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_flags`, `event_param1`, `event_param2`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_param1`, `comment`) VALUES
(237890, 0, 0, 1, 62, 0, 57100, 0, 72, 0, 0, 7, 0, 'Sunstrider follower - On gossip option select - Close gossip'),
(237890, 0, 1, 2, 61, 0, 0, 0, 64, 1, 0, 7, 0, 'Sunstrider follower - On link - Store the invoker'),
(237890, 0, 2, 3, 61, 0, 0, 0, 2, 14, 0, 1, 0, 'Sunstrider follower - On link - Set faction hostile'),
(237890, 0, 3, 4, 61, 0, 0, 0, 42, 0, 10, 1, 0, 'Sunstrider follower - On link - Health cannot drop below the floor'),
(237890, 0, 4, 0, 61, 0, 0, 0, 49, 0, 0, 7, 0, 'Sunstrider follower - On link - Attack the invoker'),
(237890, 0, 5, 6, 2, 1, 0, 15, 33, 237887, 0, 12, 1, 'Sunstrider follower - On health at the floor - Kill credit to the sparrer'),
(237890, 0, 6, 7, 61, 0, 0, 0, 2, 0, 0, 1, 0, 'Sunstrider follower - On link - Restore the template faction'),
(237890, 0, 7, 8, 61, 0, 0, 0, 142, 100, 0, 1, 0, 'Sunstrider follower - On link - Restore full health'),
(237890, 0, 8, 0, 61, 0, 0, 0, 24, 0, 0, 1, 0, 'Sunstrider follower - On link - Evade'),
(237890, 0, 9, 10, 7, 0, 0, 0, 2, 0, 0, 1, 0, 'Sunstrider follower - On evade - Restore the template faction'),
(237890, 0, 10, 0, 61, 0, 0, 0, 142, 100, 0, 1, 0, 'Sunstrider follower - On link - Restore full health'),
(238112, 0, 0, 1, 62, 0, 57100, 0, 72, 0, 0, 7, 0, 'Sunstrider follower - On gossip option select - Close gossip'),
(238112, 0, 1, 2, 61, 0, 0, 0, 64, 1, 0, 7, 0, 'Sunstrider follower - On link - Store the invoker'),
(238112, 0, 2, 3, 61, 0, 0, 0, 2, 14, 0, 1, 0, 'Sunstrider follower - On link - Set faction hostile'),
(238112, 0, 3, 4, 61, 0, 0, 0, 42, 0, 10, 1, 0, 'Sunstrider follower - On link - Health cannot drop below the floor'),
(238112, 0, 4, 0, 61, 0, 0, 0, 49, 0, 0, 7, 0, 'Sunstrider follower - On link - Attack the invoker'),
(238112, 0, 5, 6, 2, 1, 0, 15, 33, 237887, 0, 12, 1, 'Sunstrider follower - On health at the floor - Kill credit to the sparrer'),
(238112, 0, 6, 7, 61, 0, 0, 0, 2, 0, 0, 1, 0, 'Sunstrider follower - On link - Restore the template faction'),
(238112, 0, 7, 8, 61, 0, 0, 0, 142, 100, 0, 1, 0, 'Sunstrider follower - On link - Restore full health'),
(238112, 0, 8, 0, 61, 0, 0, 0, 24, 0, 0, 1, 0, 'Sunstrider follower - On link - Evade'),
(238112, 0, 9, 10, 7, 0, 0, 0, 2, 0, 0, 1, 0, 'Sunstrider follower - On evade - Restore the template faction'),
(238112, 0, 10, 0, 61, 0, 0, 0, 142, 100, 0, 1, 0, 'Sunstrider follower - On link - Restore full health'),
(238113, 0, 0, 1, 62, 0, 57100, 0, 72, 0, 0, 7, 0, 'Sunstrider follower - On gossip option select - Close gossip'),
(238113, 0, 1, 2, 61, 0, 0, 0, 64, 1, 0, 7, 0, 'Sunstrider follower - On link - Store the invoker'),
(238113, 0, 2, 3, 61, 0, 0, 0, 2, 14, 0, 1, 0, 'Sunstrider follower - On link - Set faction hostile'),
(238113, 0, 3, 4, 61, 0, 0, 0, 42, 0, 10, 1, 0, 'Sunstrider follower - On link - Health cannot drop below the floor'),
(238113, 0, 4, 0, 61, 0, 0, 0, 49, 0, 0, 7, 0, 'Sunstrider follower - On link - Attack the invoker'),
(238113, 0, 5, 6, 2, 1, 0, 15, 33, 237887, 0, 12, 1, 'Sunstrider follower - On health at the floor - Kill credit to the sparrer'),
(238113, 0, 6, 7, 61, 0, 0, 0, 2, 0, 0, 1, 0, 'Sunstrider follower - On link - Restore the template faction'),
(238113, 0, 7, 8, 61, 0, 0, 0, 142, 100, 0, 1, 0, 'Sunstrider follower - On link - Restore full health'),
(238113, 0, 8, 0, 61, 0, 0, 0, 24, 0, 0, 1, 0, 'Sunstrider follower - On link - Evade'),
(238113, 0, 9, 10, 7, 0, 0, 0, 2, 0, 0, 1, 0, 'Sunstrider follower - On evade - Restore the template faction'),
(238113, 0, 10, 0, 61, 0, 0, 0, 142, 100, 0, 1, 0, 'Sunstrider follower - On link - Restore full health');
