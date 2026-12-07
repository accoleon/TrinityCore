-- Platform Adjustments (65751): an Unstable Arcane Energy 185775 is dispelled by a spell click that casts
-- Stabilized Arcane Energy 381695 at it, offered only while 65751 is incomplete; the spell script credits the clicker.
UPDATE `creature_template` SET `npcflag` = `npcflag` | 0x1000000 WHERE `entry` = 185775;

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` = 185775;
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES
(185775, 381695, 1, 0);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 18 AND `SourceGroup` = 185775 AND `SourceEntry` = 381695;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 13 AND `SourceEntry` = 381695;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(18, 185775, 381695, 0, 0, 47, 0, 65751, 8, 0, '', 0, 0, 0, '', 'Unstable Arcane Energy - spell click Stabilized Arcane Energy only while Platform Adjustments is incomplete'),
(13, 1, 381695, 0, 0, 31, 0, 3, 185775, 0, '', 0, 0, 0, '', 'Stabilized Arcane Energy - targets Unstable Arcane Energy');

DELETE FROM `spell_script_names` WHERE `spell_id` = 381695;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(381695, 'spell_azure_span_stabilized_arcane_energy');
