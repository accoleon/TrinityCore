-- The Twin Fangs (DungeonEncounter 3421): Caustic Globule, areatrigger 42396 (created by 1289993, SPELL_EFFECT_CREATE_AREATRIGGER
-- 179, EffectMiscValue 42396, 10 s), formed by Vexhul's script where each acid splash of Caustic Deluge (1289994) lands. No sniff:
-- a sphere of 2.5 yd. at_twin_fangs_caustic_globule gives the first player inside 1289201 and one Eternal Venom stack and removes
-- the globule; one nobody touched ruptures as it expires (1290338 on every player). spell_vexhul_caustic_globule_rupture adds
-- one Eternal Venom stack to each player the rupture hits.

DELETE FROM `areatrigger_create_properties` WHERE `Id`=42396;
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Speed`, `ShapeData0`, `ShapeData1`, `ScriptName`) VALUES
(42396, 0, 42396, 0, 0, 2.5, 2.5, 'at_twin_fangs_caustic_globule');

DELETE FROM `areatrigger_template` WHERE `Id`=42396;
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`) VALUES
(42396, 0);

DELETE FROM `spell_script_names` WHERE `spell_id`=1290338;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1290338, 'spell_vexhul_caustic_globule_rupture');
