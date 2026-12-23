-- The Hoardmonger (241812, Den of Nalorakk) Normal abilities.
-- Spell scripts (boss_the_hoardmonger.cpp)
-- Areatriggers. The spell effect (SPELL_EFFECT_CREATE_AREATRIGGER, MiscValue 37715 / 37759) looks the create properties up
-- with IsCustom = 0, so both rows are IsCustom 0 (ids that no client AreaTrigger or upstream row uses).
-- 37715 Rotten Mushroom (spell 1234740, 12 s): sphere radius 2 yd, a step on it gives Toxic Spores and destroys it.
-- 37759 Bonespike (spell 1235192, 45 s): sphere radius 2.5 yd, applies Bonespiked on enter.
-- The summoned Path Helper (257117) and Rotten Mushroom (244584) carry ContentTuningID 0 (level 1): give them the boss's tuning.

DELETE FROM `areatrigger_create_properties` WHERE `Id`=37715;
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `ShapeData0`, `ShapeData1`, `ScriptName`) VALUES
(37715, 0, 37715, 0, 2, 2, 'at_hoardmonger_rotten_mushroom');

DELETE FROM `areatrigger_template` WHERE `Id` IN (37715, 37759);
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`) VALUES
(37715, 0),
(37759, 0);

DELETE FROM `creature_template_difficulty` WHERE `Entry` IN (244584, 257117);
INSERT INTO `creature_template_difficulty` (`Entry`, `DifficultyID`, `ContentTuningID`, `CreatureDifficultyID`, `TypeFlags`, `TypeFlags2`) VALUES
(244584, 0, 3906, 323928, 16777216, 16),
(257117, 0, 3906, 340184, 1075839048, 34);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (1234233, 1235129, 1245593);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1234233, 'spell_hoardmonger_spoiled_supplies'),
(1235129, 'spell_hoardmonger_bonespike_slam'),
(1245593, 'spell_hoardmonger_putrid_burst');
