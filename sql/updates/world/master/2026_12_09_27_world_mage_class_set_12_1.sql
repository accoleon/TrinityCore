-- Mage 12.1 class set bonuses: Frost 4pc 1296586 (Glacial Spike procs Rapid Refreezing 1310248) and Rapid Refreezing's Icicles.
-- The proc takes a successful cast (ProcFlags2 0x4): Glacial Spike carries only a dummy effect, so the core may count its cast as helpful.
-- The Arcane 2pc / 4pc and Frost 2pc are read by the Arcane Missiles, Arcane Blast, Prismatic Bolt and Ice Lance scripts.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_mage_frost_class_set_4pc','spell_mage_rapid_refreezing');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(1296586,'spell_mage_frost_class_set_4pc'),
(1310248,'spell_mage_rapid_refreezing');

DELETE FROM `spell_proc` WHERE `SpellId`=1296586;
INSERT INTO `spell_proc` (`SpellId`,`SchoolMask`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`SpellFamilyMask2`,`SpellFamilyMask3`,`ProcFlags`,`ProcFlags2`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`DisableEffectsMask`,`ProcsPerMinute`,`Chance`,`Cooldown`,`Charges`) VALUES
(1296586,0,3,0,0,0,0,0x10000,0x4,0x7,0x1,0,0,0x1,0,100,0,0);
