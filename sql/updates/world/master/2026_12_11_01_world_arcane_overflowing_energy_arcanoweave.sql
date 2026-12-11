-- Overflowing Energy 390218 (spell_mage.cpp): stacks 394195 on a damaging hit of Arcane Barrage, Fireball or Frostbolt
-- that does not crit, removed by a crit. Arcanoweave Lining 1229511 (spell_item.cpp): grants Arcanoweave Insight 1229746.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_mage_overflowing_energy','spell_item_arcanoweave_lining');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(390218,'spell_mage_overflowing_energy'),
(1229511,'spell_item_arcanoweave_lining');

DELETE FROM `spell_proc` WHERE `SpellId`=390218;
INSERT INTO `spell_proc` (`SpellId`,`SchoolMask`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`SpellFamilyMask2`,`SpellFamilyMask3`,`ProcFlags`,`ProcFlags2`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`DisableEffectsMask`,`ProcsPerMinute`,`Chance`,`Cooldown`,`Charges`) VALUES
(390218,0,3,0,0,0,0,0x10000,0,1,2,0x3,0,0,0,100,0,0);
