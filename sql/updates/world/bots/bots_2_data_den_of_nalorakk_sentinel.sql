-- Sentinel of Winter (244100) Normal abilities: spell scripts, the adds' scripts, and the areatriggers the spells create.
-- Spell effect 179 (CREATE_AREATRIGGER) looks its areatrigger up as (EffectMiscValue, IsCustom = 0), so the rows are
-- IsCustom = 0 with the ids the DB2 spells name; no DB2 AreaTrigger row exists for them, so the template rows are ours.
-- Raging Squall (244696, summoned by 1235635) and Fractured Shivercore (244759, summoned by 1235795).
-- 244696's two sniffed models are invisible stalkers; 250992 is the visible Raging Squall model (display 109236).
-- Areatriggers. Shapes are sphere radii (ShapeData0 = radius):
-- 37676 Snowdrift: a pile of snow, 5 yd.
-- 37817 / 40573 Frozen Tempest eye (37817 on the other difficulties, 40573 the Normal override): 10 yd around the boss.
-- 43142 Frozen Tempest storm: 40 yd, covers the arena and pushes every player in it.

DELETE FROM `areatrigger_create_properties` WHERE `Id`=43142;
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `ShapeData0`, `ShapeData1`, `ScriptName`) VALUES
(43142, 0, 43142, 0, 40, 40, 'at_sentinel_tempest_storm');

DELETE FROM `areatrigger_template` WHERE `Id` IN (37676, 37817, 40573, 43142);
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`) VALUES
(37676, 0),
(37817, 0),
(40573, 0),
(43142, 0);

UPDATE `creature_template` SET `faction`=16, `ScriptName`='npc_sentinel_raging_squall' WHERE `entry`=244696;
UPDATE `creature_template` SET `faction`=16, `ScriptName`='npc_sentinel_fractured_shivercore' WHERE `entry`=244759;

DELETE FROM `creature_template_model` WHERE `CreatureID`=244696;
INSERT INTO `creature_template_model` (`CreatureID`, `Idx`, `CreatureDisplayID`, `Probability`) VALUES
(244696, 0, 109236, 1);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (1235548, 1235623, 1235783, 1235795, 1263590, 1263597);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1235548, 'spell_sentinel_glacial_torment'),
(1235623, 'spell_sentinel_raging_squall'),
(1235783, 'spell_sentinel_shattering_frostspike'),
(1235795, 'spell_sentinel_frostspike_impact'),
(1263590, 'spell_sentinel_rimeshatter_damage'),
(1263597, 'spell_sentinel_rimeshatter_damage');
