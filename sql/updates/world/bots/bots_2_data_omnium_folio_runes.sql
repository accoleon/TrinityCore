-- Omnium Folio runes: spell scripts and proc data
-- Proc flags, chance, procs per minute and cooldown come from SpellAuraOptions (0 = the DB2 value):
-- Unleashed Fire 9 procs per minute on the spells the player casts; Void-Touched Orbs 1 s and Void-Tainted Shell 30 s, triggered
-- spells and hits included.

DELETE FROM `spell_proc` WHERE `SpellId` IN (1279599, 1279604, 1287425);
INSERT INTO `spell_proc` (`SpellId`, `SpellTypeMask`, `SpellPhaseMask`, `AttributesMask`) VALUES
(1279599, 7, 2, 0),
(1279604, 1, 2, 2),
(1287425, 3, 2, 2);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (1263002, 1279599, 1279604, 1286716, 1286721, 1286970, 1287425, 1287663, 1287665, 1287955, 1288183, 1289063);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1263002, 'spell_omnium_folio_core_rune_hit'),
(1279599, 'spell_omnium_folio_unleashed_fire'),
(1279604, 'spell_omnium_folio_void_tainted_shell'),
(1286716, 'spell_omnium_folio_core_rune_hit'),
(1286721, 'spell_omnium_folio_core_rune_hit'),
(1286970, 'spell_omnium_folio_core_rune_hit'),
(1287425, 'spell_omnium_folio_void_touched_orbs'),
(1287663, 'spell_omnium_folio_lingering'),
(1287665, 'spell_omnium_folio_lingering'),
(1287955, 'spell_omnium_folio_void_tainted_shell_buff'),
(1288183, 'spell_omnium_folio_power'),
(1289063, 'spell_omnium_folio_echoes_curse');
