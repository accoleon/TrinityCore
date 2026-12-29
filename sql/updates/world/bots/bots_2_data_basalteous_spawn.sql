-- Basalteous, the creature the Igneous Core quest's last objective kills: a hostile, level-scaled spawn in the
-- small cave, seen by a player whose fourth core is placed while the quest is in the log (in progress or complete).
-- The phase holds while the fourth core objective is credited and the quest is in progress or complete.
-- Engaging Basalteous credits the hidden lure objective, which the sequenced kill objective waits on.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=23676 AND `SourceEntry`=14717;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(26, 23676, 14717, 0, 0, 47, 0, 82467, 10, 0, '', 'See Basalteous - Gems Are Forever in progress or complete'),
(26, 23676, 14717, 0, 0, 48, 0, 450055, 0, 1, '', 'See Basalteous - fourth core placed');

DELETE FROM `creature` WHERE `guid`=99816660;
INSERT INTO `creature` (`guid`, `id`, `map`, `PhaseId`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99816660, 223932, 2552, 23676, 606.822, -1235.21, -2.39404, 2.98786, 60);

DELETE FROM `creature_loot_template` WHERE `Entry`=223932;
INSERT INTO `creature_loot_template` (`Entry`, `ItemType`, `Item`, `QuestRequired`, `MinCount`, `MaxCount`, `Comment`) VALUES
(223932, 0, 220737, 1, 1, 1, 'Basalteous'),
(223932, 2, 3008, 0, 100, 150, 'Basalteous'),
(223932, 2, 3284, 0, 1, 15, 'Basalteous');

UPDATE `creature_template` SET `faction`=14, `AIName`='SmartAI' WHERE `entry`=223932;

DELETE FROM `creature_template_difficulty` WHERE `Entry`=223932;
INSERT INTO `creature_template_difficulty` (`Entry`, `DifficultyID`, `ContentTuningID`, `HealthScalingExpansion`, `HealthModifier`, `DamageModifier`, `CreatureDifficultyID`, `TypeFlags`, `TypeFlags2`, `LootID`) VALUES
(223932, 0, 2677, 10, 0.3, 0.1, 274794, 512, 64, 223932);

DELETE FROM `phase_area` WHERE `AreaId`=14717 AND `PhaseId`=23676;
INSERT INTO `phase_area` (`AreaId`, `PhaseId`, `Comment`) VALUES
(14717, 23676, 'See Basalteous in the Igneous Core cave');

DELETE FROM `smart_scripts` WHERE `entryorguid`=223932 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `action_type`, `action_param1`, `action_param_string`, `target_type`, `target_param_string`, `comment`) VALUES
(223932, 0, 0, 0, 4, 33, 224135, '', 7, '', 'Basalteous - On Aggro - Quest Credit \'Basalteous lured\'');

-- The fourth core re-evaluates the player's phases, so the cave shows Basalteous at once.
DELETE FROM `quest_objectives_completion_effect` WHERE `ObjectiveID`=450055;
INSERT INTO `quest_objectives_completion_effect` (`ObjectiveID`, `UpdatePhaseShift`) VALUES (450055, 1);
