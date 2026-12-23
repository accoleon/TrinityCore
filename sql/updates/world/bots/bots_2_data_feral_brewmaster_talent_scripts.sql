-- Feral Druid and Brewmaster Monk talent scripts.
-- 441812 Dreadful Wound: its bleed-damage-taken effects belong to Exacerbating Wounds 1271839
-- 1244079 Frantic Frenzy: the core keeps the bleed's next tick at a refresh, so the strike has no script of its own
-- 400629 Spirit of the Ox: Blackout Kick (class mask word 0 0x10) can summon a Healing Sphere, at the talent's procs per minute
-- 392883 Vivacious Vivification: the empowered Vivify or Sheilun's Gift heals more
-- 102793 Ursol's Vortex: its area trigger slows the enemies inside and pulls each one back the first time it leaves

DELETE FROM `areatrigger_create_properties` WHERE `Id`=314;
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `TimeToTargetScale`, `ShapeData0`, `ShapeData1`, `ScriptName`, `VerifiedBuild`) VALUES
(314, 0, 3020, 0, 10000, 8, 8, 'at_dru_ursols_vortex', 40120);

DELETE FROM `spell_proc` WHERE `SpellId`=400629;
INSERT INTO `spell_proc` (`SpellId`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellTypeMask`, `SpellPhaseMask`) VALUES
(400629, 53, 16, 1, 2);

DELETE FROM `spell_script_names` WHERE `spell_id`=400629;
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((116670, 'spell_monk_vivacious_vivification_heal'), (399491, 'spell_monk_vivacious_vivification_heal'), (441812, 'spell_dru_dreadful_wound_exacerbate'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(116670, 'spell_monk_vivacious_vivification_heal'),
(399491, 'spell_monk_vivacious_vivification_heal'),
(400629, 'spell_monk_spirit_of_the_ox'),
(441812, 'spell_dru_dreadful_wound_exacerbate');
