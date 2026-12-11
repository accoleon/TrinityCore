-- Omnium Folio runes: spell scripts and proc data
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_omnium_folio_power','spell_omnium_folio_unleashed_fire','spell_omnium_folio_void_touched_orbs','spell_omnium_folio_core_rune_hit','spell_omnium_folio_lingering','spell_omnium_folio_echoes_curse','spell_omnium_folio_void_tainted_shell','spell_omnium_folio_void_tainted_shell_buff');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1288183, 'spell_omnium_folio_power'),
(1279599, 'spell_omnium_folio_unleashed_fire'),
(1287425, 'spell_omnium_folio_void_touched_orbs'),
(1286970, 'spell_omnium_folio_core_rune_hit'),
(1263002, 'spell_omnium_folio_core_rune_hit'),
(1286716, 'spell_omnium_folio_core_rune_hit'),
(1286721, 'spell_omnium_folio_core_rune_hit'),
(1287663, 'spell_omnium_folio_lingering'),
(1287665, 'spell_omnium_folio_lingering'),
(1289063, 'spell_omnium_folio_echoes_curse'),
(1279604, 'spell_omnium_folio_void_tainted_shell'),
(1287955, 'spell_omnium_folio_void_tainted_shell_buff');

-- Proc flags, chance, procs per minute and cooldown come from SpellAuraOptions (0 = the DB2 value):
-- Unleashed Fire 9 procs per minute on the spells the player casts; Void-Touched Orbs 1 s and Void-Tainted Shell 30 s, triggered
-- spells and hits included.
DELETE FROM `spell_proc` WHERE `SpellId` IN (1279599, 1287425, 1279604);
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
(1279599, 0, 0, 0, 0, 0, 0, 0, 0, 0x7, 0x2, 0, 0x0, 0, 0, 0, 0, 0),
(1287425, 0, 0, 0, 0, 0, 0, 0, 0, 0x3, 0x2, 0, 0x2, 0, 0, 0, 0, 0),
(1279604, 0, 0, 0, 0, 0, 0, 0, 0, 0x1, 0x2, 0, 0x2, 0, 0, 0, 0, 0);
