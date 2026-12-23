-- Sunstrider Isle: the chain of the fiendish book, the training spars and the duel with the prodigy.
-- The books' item comes from flying codices and sedated spellbooks; each follower is asked to spar through gossip
-- and yields the credit at the health floor; the prodigy waits on top of the tower and returns quickly for the next
-- player. Spawns sit in phase 0.

SET @CODEX := 237885;
SET @FOLLOWER1 := 237890;
SET @FOLLOWER2 := 238112;
SET @FOLLOWER3 := 238113;
SET @BOSS := 237912;
SET @CREDIT := 237887;
SET @SPARQUEST := 86998;
SET @GIVER1 := 237904;
SET @GIVER2 := 237905;
SET @GIVER1GUID := 99482343;
SET @GIVER2GUID := 99482344;
SET @BOOK := 516363;
SET @PAGE := 235808;
SET @MENU := 57100;
SET @OPTION := 0;
SET @GOSSIPOPTION := 132313;
SET @NPCTEXT := 1;
SET @FRIENDLY := 35;
SET @HOSTILE := 14;
SET @SPARRER := 1;
SET @FLOORPCT := 10;
SET @BESTEDPCT := 15;
SET @CONTENT := 3085;
SET @CGUID := 99898100;
SET @GOGUID := 99898100;

-- Factions: the codices are neutral and attackable, the followers friendly until the spar (a neutral creature can be
-- attacked without being asked, and its death would credit the objective), the prodigy hostile.
UPDATE `creature_template` SET `faction` = 7 WHERE `entry` = @CODEX;
UPDATE `creature_template` SET `faction` = @FRIENDLY, `npcflag` = 1, `AIName` = 'SmartAI' WHERE `entry` IN (@FOLLOWER1, @FOLLOWER2, @FOLLOWER3);
UPDATE `creature_template` SET `faction` = @HOSTILE WHERE `entry` = @BOSS;

-- The content level range matches the quests'; health and damage modifiers stay.
UPDATE `creature_template_difficulty` SET `ContentTuningID` = @CONTENT WHERE `Entry` IN (@CODEX, @FOLLOWER1, @FOLLOWER2, @FOLLOWER3, @BOSS) AND `DifficultyID` = 0;

DELETE FROM `creature` WHERE `guid` BETWEEN @CGUID AND @CGUID+17;
INSERT INTO `creature` (`guid`, `id`, `map`, `spawnDifficulties`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `MovementType`, `VerifiedBuild`) VALUES
(@CGUID+0, @FOLLOWER1, 0, '0', 0, 0, -1, 0, 1, 8963.85, -3440.24, 35.0545, 5.67759, 300, 0, 0, 0, 0),
(@CGUID+1, @FOLLOWER2, 0, '0', 0, 0, -1, 0, 1, 9028.35, -3489.8, 34.3645, 6.17443, 300, 0, 0, 0, 0),
(@CGUID+2, @FOLLOWER3, 0, '0', 0, 0, -1, 0, 1, 9014.27, -3425.68, 55.3539, 0.585956, 300, 0, 0, 0, 0),
(@CGUID+3, @FOLLOWER2, 0, '0', 0, 0, -1, 0, 1, 9043.65, -3435.67, 55.2683, 3.03857, 300, 0, 0, 0, 0),
(@CGUID+4, @FOLLOWER1, 0, '0', 0, 0, -1, 0, 1, 9035.05, -3431.59, 55.9025, 3.40226, 300, 0, 0, 0, 0),
(@CGUID+5, @FOLLOWER3, 0, '0', 0, 0, -1, 0, 1, 9026.35, -3449.44, 55.2845, 6.00037, 300, 0, 0, 0, 0),
(@CGUID+6, @FOLLOWER1, 0, '0', 0, 0, -1, 0, 1, 8992.62, -3474.15, 63.6325, 4.28362, 300, 0, 0, 0, 0),
(@CGUID+7, @FOLLOWER2, 0, '0', 0, 0, -1, 0, 1, 8979.14, -3485.95, 63.2042, 1.0986, 300, 0, 0, 0, 0),
(@CGUID+8, @FOLLOWER3, 0, '0', 0, 0, -1, 0, 1, 8959.71, -3472.53, 66.6302, 1.1151, 300, 0, 0, 0, 0),
(@CGUID+9, @FOLLOWER1, 0, '0', 0, 0, -1, 0, 1, 8929.66, -3488.18, 62.5347, 3.48272, 300, 0, 0, 0, 0),
(@CGUID+10, @FOLLOWER2, 0, '0', 0, 0, -1, 0, 1, 8933.52, -3468.08, 62.4831, 2.20972, 300, 0, 0, 0, 0),
(@CGUID+11, @BOSS, 0, '0', 0, 0, -1, 0, 0, 9011.8, -3447.91, 174.759, 4.78457, 60, 0, 0, 0, 0),
(@CGUID+12, @CODEX, 0, '0', 0, 0, -1, 0, 0, 9083, -3471.4, 33.57, 3.14, 120, 2, 0, 1, 0),
(@CGUID+13, @CODEX, 0, '0', 0, 0, -1, 0, 0, 9059.8, -3471.4, 33.55, 0, 120, 2, 0, 1, 0),
(@CGUID+14, @CODEX, 0, '0', 0, 0, -1, 0, 0, 9080, -3478.5, 33.53, 1.57, 120, 2, 0, 1, 0),
(@CGUID+15, @CODEX, 0, '0', 0, 0, -1, 0, 0, 8984.5, -3433.8, 35.06, 5.23, 120, 2, 0, 1, 0),
(@CGUID+16, @CODEX, 0, '0', 0, 0, -1, 0, 0, 8982, -3542, 30.05, 1.57, 120, 2, 0, 1, 0),
(@CGUID+17, @CODEX, 0, '0', 0, 0, -1, 0, 0, 8921.7, -3546.8, 44.35, 1.57, 120, 2, 0, 1, 0);

-- The quest givers stand at their own points.
UPDATE `creature` SET `position_x` = 8987.34, `position_y` = -3374.75, `position_z` = 48.3755, `orientation` = 5.01204 WHERE `guid` = @GIVER1GUID AND `id` = @GIVER1;
UPDATE `creature` SET `position_x` = 8993.26, `position_y` = -3480.99, `position_z` = 82.7478, `orientation` = 2.15485 WHERE `guid` = @GIVER2GUID AND `id` = @GIVER2;

-- The sedated spellbook: a chest whose loot is the quest item.
UPDATE `gameobject_template` SET `Data1` = @BOOK, `Data2` = 0 WHERE `entry` = @BOOK;
DELETE FROM `gameobject_loot_template` WHERE `Entry` = @BOOK;
INSERT INTO `gameobject_loot_template` (`Entry`, `ItemType`, `Item`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`, `Comment`) VALUES
(@BOOK, 0, @PAGE, 100, 1, 1, 0, 1, 1, NULL);
DELETE FROM `gameobject` WHERE `guid` BETWEEN @GOGUID AND @GOGUID+16;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `spawnDifficulties`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`, `VerifiedBuild`) VALUES
(@GOGUID+0, @BOOK, 0, '0', 0, 0, -1, 9061.98, -3470.19, 33.5411, 2.66483, 0, 0, -0.971721, -0.236132, 300, 255, 1, 0),
(@GOGUID+1, @BOOK, 0, '0', 0, 0, -1, 9079.94, -3474.28, 33.5692, 6.01239, 0, 0, -0.134986, 0.990848, 300, 255, 1, 0),
(@GOGUID+2, @BOOK, 0, '0', 0, 0, -1, 9099.78, -3465.23, 38.4285, 0.126262, 0, 0, -0.0630892, -0.998008, 300, 255, 1, 0),
(@GOGUID+3, @BOOK, 0, '0', 0, 0, -1, 9023.05, -3429.68, 56.2155, 3.4573, 0, 0, -0.987567, 0.157197, 300, 255, 1, 0),
(@GOGUID+4, @BOOK, 0, '0', 0, 0, -1, 9032.28, -3438.69, 56.3189, 2.97391, 0, 0, -0.996488, -0.0837412, 300, 255, 1, 0),
(@GOGUID+5, @BOOK, 0, '0', 0, 0, -1, 9005.28, -3479.27, 64.2948, 5.64528, 0, 0, -0.31357, 0.949565, 300, 255, 1, 0),
(@GOGUID+6, @BOOK, 0, '0', 0, 0, -1, 8997.14, -3477.38, 63.9846, 3.88285, 0, 0, -0.9321, 0.362201, 300, 255, 1, 0),
(@GOGUID+7, @BOOK, 0, '0', 0, 0, -1, 8987.25, -3474.43, 63.9718, 3.67995, 0, 0, -0.963989, 0.265942, 300, 255, 1, 0),
(@GOGUID+8, @BOOK, 0, '0', 0, 0, -1, 8979.2, -3483.89, 64.2693, 2.8267, 0, 0, -0.987631, -0.156795, 300, 255, 1, 0),
(@GOGUID+9, @BOOK, 0, '0', 0, 0, -1, 8938.22, -3487.02, 63.6025, 3.50353, 0, 0, -0.98367, 0.179982, 300, 255, 1, 0),
(@GOGUID+10, @BOOK, 0, '0', 0, 0, -1, 8932.45, -3465.46, 63.5618, 2.56585, 0, 0, -0.958851, -0.283912, 300, 255, 1, 0),
(@GOGUID+11, @BOOK, 0, '0', 0, 0, -1, 8924.38, -3538.14, 45.4256, 5.91767, 0, 0, -0.181742, 0.983346, 300, 255, 1, 0),
(@GOGUID+12, @BOOK, 0, '0', 0, 0, -1, 8991.47, -3478.2, 83.3607, 5.91964, 0, 0, -0.180775, 0.983525, 300, 255, 1, 0),
(@GOGUID+13, @BOOK, 0, '0', 0, 0, -1, 8981.51, -3475.89, 83.8606, 3.93221, 0, 0, -0.922877, 0.385095, 300, 255, 1, 0),
(@GOGUID+14, @BOOK, 0, '0', 0, 0, -1, 9019.09, -3522.96, 90.8239, 5.21787, 0, 0, -0.507825, 0.86146, 300, 255, 1, 0),
(@GOGUID+15, @BOOK, 0, '0', 0, 0, -1, 8938.08, -3519.84, 104.788, 2.86073, 0, 0, -0.990156, -0.13997, 300, 255, 1, 0),
(@GOGUID+16, @BOOK, 0, '0', 0, 0, -1, 8945.33, -3512.48, 104.218, 1.56472, 0, 0, -0.704954, -0.709253, 300, 255, 1, 0);

-- The spar option of the followers.
DELETE FROM `gossip_menu` WHERE `MenuID` = @MENU;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES
(@MENU, @NPCTEXT, 0);
DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (@FOLLOWER1, @FOLLOWER2, @FOLLOWER3);
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`, `VerifiedBuild`) VALUES
(@FOLLOWER1, @MENU, 0),
(@FOLLOWER2, @MENU, 0),
(@FOLLOWER3, @MENU, 0);
DELETE FROM `gossip_menu_option` WHERE `MenuID` = @MENU;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionNpc`, `OptionText`, `OptionBroadcastTextID`, `Language`, `Flags`, `ActionMenuID`, `ActionPoiID`, `GossipNpcOptionID`, `BoxCoded`, `BoxMoney`, `BoxText`, `BoxBroadcastTextID`, `SpellID`, `OverrideIconID`, `VerifiedBuild`) VALUES
(@MENU, @GOSSIPOPTION, @OPTION, 0, '<Explain situation and ask to spar.>', 0, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 0);

-- The option shows while the quest is in the log and incomplete.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 15 AND `SourceGroup` = @MENU AND `SourceEntry` = @OPTION;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(15, @MENU, @OPTION, 0, 0, 47, 0, @SPARQUEST, 8, 0, '', 0, 0, 0, '', 'Sunstrider followers - show the spar option while the training quest is incomplete');

-- A spar: the follower turns hostile and attacks the player who asked, cannot drop below the floor, and at the floor
-- credits that player once and resets; full health keeps the floor event from firing again on the way home. An evade
-- ends the hostility.
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (@FOLLOWER1, @FOLLOWER2, @FOLLOWER3) AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `Difficulties`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param_string`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `action_param7`, `action_param_string`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_param_string`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(@FOLLOWER1, 0, 0, 1, '', 62, 0, 100, 0, @MENU, @OPTION, 0, 0, 0, '', 72, 0, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Sunstrider follower - On gossip option select - Close gossip'),
(@FOLLOWER1, 0, 1, 2, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 64, @SPARRER, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Sunstrider follower - On link - Store the invoker'),
(@FOLLOWER1, 0, 2, 3, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 2, @HOSTILE, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Sunstrider follower - On link - Set faction hostile'),
(@FOLLOWER1, 0, 3, 4, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 42, 0, @FLOORPCT, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Sunstrider follower - On link - Health cannot drop below the floor'),
(@FOLLOWER1, 0, 4, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 49, 0, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Sunstrider follower - On link - Attack the invoker'),
(@FOLLOWER1, 0, 5, 6, '', 2, 0, 100, 1, 0, @BESTEDPCT, 0, 0, 0, '', 33, @CREDIT, 0, 0, 0, 0, 0, 0, NULL, 12, @SPARRER, 0, 0, 0, NULL, 0, 0, 0, 0, 'Sunstrider follower - On health at the floor - Kill credit to the sparrer'),
(@FOLLOWER1, 0, 6, 7, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 2, 0, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Sunstrider follower - On link - Restore the template faction'),
(@FOLLOWER1, 0, 7, 8, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 142, 100, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Sunstrider follower - On link - Restore full health'),
(@FOLLOWER1, 0, 8, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 24, 0, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Sunstrider follower - On link - Evade'),
(@FOLLOWER1, 0, 9, 10, '', 7, 0, 100, 0, 0, 0, 0, 0, 0, '', 2, 0, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Sunstrider follower - On evade - Restore the template faction'),
(@FOLLOWER1, 0, 10, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 142, 100, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Sunstrider follower - On link - Restore full health'),
(@FOLLOWER2, 0, 0, 1, '', 62, 0, 100, 0, @MENU, @OPTION, 0, 0, 0, '', 72, 0, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Sunstrider follower - On gossip option select - Close gossip'),
(@FOLLOWER2, 0, 1, 2, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 64, @SPARRER, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Sunstrider follower - On link - Store the invoker'),
(@FOLLOWER2, 0, 2, 3, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 2, @HOSTILE, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Sunstrider follower - On link - Set faction hostile'),
(@FOLLOWER2, 0, 3, 4, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 42, 0, @FLOORPCT, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Sunstrider follower - On link - Health cannot drop below the floor'),
(@FOLLOWER2, 0, 4, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 49, 0, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Sunstrider follower - On link - Attack the invoker'),
(@FOLLOWER2, 0, 5, 6, '', 2, 0, 100, 1, 0, @BESTEDPCT, 0, 0, 0, '', 33, @CREDIT, 0, 0, 0, 0, 0, 0, NULL, 12, @SPARRER, 0, 0, 0, NULL, 0, 0, 0, 0, 'Sunstrider follower - On health at the floor - Kill credit to the sparrer'),
(@FOLLOWER2, 0, 6, 7, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 2, 0, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Sunstrider follower - On link - Restore the template faction'),
(@FOLLOWER2, 0, 7, 8, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 142, 100, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Sunstrider follower - On link - Restore full health'),
(@FOLLOWER2, 0, 8, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 24, 0, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Sunstrider follower - On link - Evade'),
(@FOLLOWER2, 0, 9, 10, '', 7, 0, 100, 0, 0, 0, 0, 0, 0, '', 2, 0, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Sunstrider follower - On evade - Restore the template faction'),
(@FOLLOWER2, 0, 10, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 142, 100, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Sunstrider follower - On link - Restore full health'),
(@FOLLOWER3, 0, 0, 1, '', 62, 0, 100, 0, @MENU, @OPTION, 0, 0, 0, '', 72, 0, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Sunstrider follower - On gossip option select - Close gossip'),
(@FOLLOWER3, 0, 1, 2, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 64, @SPARRER, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Sunstrider follower - On link - Store the invoker'),
(@FOLLOWER3, 0, 2, 3, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 2, @HOSTILE, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Sunstrider follower - On link - Set faction hostile'),
(@FOLLOWER3, 0, 3, 4, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 42, 0, @FLOORPCT, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Sunstrider follower - On link - Health cannot drop below the floor'),
(@FOLLOWER3, 0, 4, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 49, 0, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Sunstrider follower - On link - Attack the invoker'),
(@FOLLOWER3, 0, 5, 6, '', 2, 0, 100, 1, 0, @BESTEDPCT, 0, 0, 0, '', 33, @CREDIT, 0, 0, 0, 0, 0, 0, NULL, 12, @SPARRER, 0, 0, 0, NULL, 0, 0, 0, 0, 'Sunstrider follower - On health at the floor - Kill credit to the sparrer'),
(@FOLLOWER3, 0, 6, 7, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 2, 0, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Sunstrider follower - On link - Restore the template faction'),
(@FOLLOWER3, 0, 7, 8, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 142, 100, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Sunstrider follower - On link - Restore full health'),
(@FOLLOWER3, 0, 8, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 24, 0, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Sunstrider follower - On link - Evade'),
(@FOLLOWER3, 0, 9, 10, '', 7, 0, 100, 0, 0, 0, 0, 0, 0, '', 2, 0, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Sunstrider follower - On evade - Restore the template faction'),
(@FOLLOWER3, 0, 10, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 142, 100, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Sunstrider follower - On link - Restore full health');
