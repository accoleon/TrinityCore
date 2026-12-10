-- The Drained Wyrm on the Silvermoon platform hands out the Cracked Wyrm Core through its spell click: the click
-- spell's SPELL_EFFECT_LOOT stores its spell_loot_template entry in the clicker's bags. The click is offered only
-- while the quest that needs the core is incomplete; the core drops only for a player on that quest.
SET @WYRM := 244466;
SET @CLICK_SPELL := 1237139;
SET @LOOT := 133419;
SET @CORE := 244407;
SET @QUEST := 90819;
SET @CGUID := 99817731;

UPDATE `creature_template` SET `npcflag` = `npcflag` | 16777216 WHERE `entry` = @WYRM;

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` = @WYRM AND `spell_id` = @CLICK_SPELL;
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES
(@WYRM, @CLICK_SPELL, 1, 0);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 18 AND `SourceGroup` = @WYRM AND `SourceEntry` = @CLICK_SPELL;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(18, @WYRM, @CLICK_SPELL, 0, 0, 47, 0, @QUEST, 8, 0, 0, 0, 0, '', 'Spell click while the quest is incomplete');

DELETE FROM `spell_loot_template` WHERE `Entry` = @LOOT AND `ItemType` = 0 AND `Item` = @CORE;
INSERT INTO `spell_loot_template` (`Entry`, `ItemType`, `Item`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`, `Comment`) VALUES
(@LOOT, 0, @CORE, 100, 1, 1, 0, 1, 1, 'Cracked Wyrm Core');

DELETE FROM `creature` WHERE `guid` = @CGUID;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curHealthPct`, `MovementType`, `npcflag`, `unit_flags`, `unit_flags2`, `unit_flags3`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(@CGUID, @WYRM, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 8712.92, -4912.22, 18.98, 3.69835, 300, 0, 0, NULL, 0, NULL, 32768, NULL, NULL, '', NULL, 0);
