-- Eversong Woods, Chance Meeting: an invisible trigger at the meeting point credits the arrival of each player on the
-- quest and summons an ambusher for them. The ambusher is the player's own: nobody without the quest is attacked.

SET @QUEST := 86622;
SET @OBJECTIVE_MEET := 461630;
SET @TRIGGER := 244433;
SET @AMBUSHER := 244434;
SET @CGUID := 99899402;
SET @ITEM := 243221;

UPDATE `creature_template` SET `AIName` = 'SmartAI', `flags_extra` = `flags_extra` | 128, `unit_flags` = `unit_flags` | 33554944 WHERE `entry` = @TRIGGER;
UPDATE `creature_template` SET `faction` = 14, `BaseAttackTime` = 2000 WHERE `entry` = @AMBUSHER;
UPDATE `creature_template_difficulty` SET `ContentTuningID` = 6413, `HealthModifier` = 0.3, `DamageModifier` = 0.1 WHERE `Entry` = @AMBUSHER AND `DifficultyID` = 0;

-- The kill fills the ambusher's loot before it gives the kill credit, and the item's objective opens only with that
-- credit: a row that requires the quest drops nothing. Only the player on the quest can fight the ambusher.
UPDATE `creature_loot_template` SET `QuestRequired` = 0 WHERE `Entry` = @AMBUSHER AND `ItemType` = 0 AND `Item` = @ITEM;

DELETE FROM `creature` WHERE `guid` = @CGUID;
INSERT INTO `creature` (`guid`, `id`, `map`, `spawnDifficulties`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `MovementType`, `VerifiedBuild`) VALUES
(@CGUID, @TRIGGER, 0, '0', 0, 0, -1, 0, 0, 6152.9, -4256.62, 27.85, 0, 300, 0, 0, 0, 0);

-- Summon: despawns 60 seconds out of combat (4), a corpse included; flags 7: personal, owned by the player, attacks the player.
-- The events have no cooldown, so each player of a group that arrives together gets the credit and an ambusher.
DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` = @TRIGGER;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_chance`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `target_type`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(@TRIGGER, 0, 0, 1, 10, 100, 1, 12, 0, 0, 1, 33, @TRIGGER, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Scout Area Trigger - Player Within 12 Yards - Credit The Meeting'),
(@TRIGGER, 0, 1, 0, 61, 100, 0, 0, 0, 0, 0, 12, @AMBUSHER, 4, 60000, 0, 7, 8, 6158.05, -4256.06, 27.9548, 0.582841, 'Scout Area Trigger - Linked - Summon Cultist Ambusher'),
(@TRIGGER, 0, 2, 0, 10, 100, 1, 12, 0, 0, 1, 12, @AMBUSHER, 4, 60000, 0, 7, 8, 6158.05, -4256.06, 27.9548, 0.582841, 'Scout Area Trigger - Player Within 12 Yards - Summon Cultist Ambusher Again');

-- The meeting is credited once. A player whose ambusher or its corpse is gone with the quest still open gets another.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND `SourceEntry` = @TRIGGER AND `SourceId` = 0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(22, 1, @TRIGGER, 0, 0, 47, 0, @QUEST, 8, 0, 0, 'Scout Area Trigger - meeting while Chance Meeting is in progress'),
(22, 1, @TRIGGER, 0, 0, 48, 0, @OBJECTIVE_MEET, 0, 0, 0, 'Scout Area Trigger - meeting until it is credited'),
(22, 3, @TRIGGER, 0, 0, 47, 0, @QUEST, 8, 0, 0, 'Scout Area Trigger - another ambusher while Chance Meeting is in progress'),
(22, 3, @TRIGGER, 0, 0, 48, 0, @OBJECTIVE_MEET, 0, 1, 0, 'Scout Area Trigger - another ambusher after the meeting is credited'),
(22, 3, @TRIGGER, 0, 0, 29, 0, @AMBUSHER, 50, 0, 1, 'Scout Area Trigger - another ambusher while none is alive'),
(22, 3, @TRIGGER, 0, 0, 29, 0, @AMBUSHER, 50, 1, 1, 'Scout Area Trigger - another ambusher while no corpse lies there');
