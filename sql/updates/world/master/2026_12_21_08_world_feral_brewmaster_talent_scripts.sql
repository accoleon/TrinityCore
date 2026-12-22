-- Feral Druid and Brewmaster Monk talent scripts.
-- 441812 Dreadful Wound: its bleed-damage-taken effects belong to Exacerbating Wounds 1271839
-- 1244079 Frantic Frenzy: the core keeps the bleed's next tick at a refresh, so the strike has no script of its own
-- 400629 Spirit of the Ox: Blackout Kick (class mask word 0 0x10) can summon a Healing Sphere, at the talent's procs per minute
-- 392883 Vivacious Vivification: the empowered Vivify or Sheilun's Gift heals more
-- 102793 Ursol's Vortex: its area trigger slows the enemies inside and pulls each one back the first time it leaves
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_dru_dreadful_wound_exacerbate','spell_dru_frantic_frenzy_strike','spell_monk_spirit_of_the_ox','spell_monk_vivacious_vivification_heal');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(441812,'spell_dru_dreadful_wound_exacerbate'),
(400629,'spell_monk_spirit_of_the_ox'),
(116670,'spell_monk_vivacious_vivification_heal'),
(399491,'spell_monk_vivacious_vivification_heal');

DELETE FROM `spell_proc` WHERE `SpellId`=400629;
INSERT INTO `spell_proc` (`SpellId`,`SchoolMask`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`SpellFamilyMask2`,`SpellFamilyMask3`,`ProcFlags`,`ProcFlags2`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`DisableEffectsMask`,`ProcsPerMinute`,`Chance`,`Cooldown`,`Charges`) VALUES
(400629,0,53,0x10,0,0,0,0x0,0x0,0x1,0x2,0x0,0x0,0,0,0,0,0);

UPDATE `areatrigger_create_properties` SET `ScriptName`='at_dru_ursols_vortex' WHERE `Id`=314 AND `IsCustom`=0;
