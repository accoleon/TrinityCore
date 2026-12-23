-- Overflowing Energy 390218 (spell_mage.cpp): stacks 394195 on a damaging hit of Arcane Barrage, Fireball or Frostbolt
-- that does not crit, removed by a crit. Arcanoweave Lining 1229511 (spell_item.cpp): grants Arcanoweave Insight 1229746.

DELETE FROM `spell_proc` WHERE `SpellId`=390218;
INSERT INTO `spell_proc` (`SpellId`, `SpellFamilyName`, `ProcFlags`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `Chance`) VALUES
(390218, 3, 65536, 1, 2, 3, 100);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (390218, 1229511);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(390218, 'spell_mage_overflowing_energy'),
(1229511, 'spell_item_arcanoweave_lining');
