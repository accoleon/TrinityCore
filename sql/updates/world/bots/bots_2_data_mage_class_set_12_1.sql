-- Mage 12.1 class set bonuses: Frost 4pc 1296586 (Glacial Spike procs Rapid Refreezing 1310248) and Rapid Refreezing's Icicles.
-- The proc takes a successful cast (ProcFlags2 0x4): Glacial Spike carries only a dummy effect, so the core may count its cast as helpful.
-- The Arcane 2pc / 4pc and Frost 2pc are read by the Arcane Missiles, Arcane Blast, Prismatic Bolt and Ice Lance scripts.

DELETE FROM `spell_proc` WHERE `SpellId`=1296586;
INSERT INTO `spell_proc` (`SpellId`, `SpellFamilyName`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `DisableEffectsMask`, `Chance`) VALUES
(1296586, 3, 65536, 4, 7, 1, 1, 100);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (1296586, 1310248);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1296586, 'spell_mage_frost_class_set_4pc'),
(1310248, 'spell_mage_rapid_refreezing');
