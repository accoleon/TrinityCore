-- Arms: Overwhelming Blades 444772 (Bladestorm strikes and Reap the Storm apply Overwhelmed 445836), Master of Warfare 1269307
-- (Heroic Strike grants Heroic Might 1292058). Retribution, Herald of the Sun: Endless Gleam 1263787 (Divine Storm and the
-- Verdicts extend Dawnlight), Walk Into Light 1263782 (Hammer of Wrath during the wings casts Blade of Justice; the wings grant
-- Holy Power and Blessing of An'she), Blessing of An'she 445200 (periodic proc of 445206).
-- Executioner's Precision 386634: Execute 163201 (SpellClassMask word 2 0x4000) as well as Massacre's Execute 281000 (0x40000).
-- Blessing of An'she 445200: its client data procs on dealt periodic damage and healing at 2 procs per minute; the aura has no
-- proc-capable effect, so the row makes it proc.

DELETE FROM `spell_proc` WHERE `SpellId`=445200;
INSERT INTO `spell_proc` (`SpellId`, `ProcFlags`, `SpellTypeMask`, `SpellPhaseMask`) VALUES
(445200, 2359296, 3, 2);
UPDATE `spell_proc` SET `SpellFamilyMask2`=278528 WHERE `SpellId`=386634;

DELETE FROM `spell_script_names` WHERE `spell_id` IN (445200, 446005);
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((24275, 'spell_pal_walk_into_light_hammer'), (31884, 'spell_pal_walk_into_light_wings'), (50622, 'spell_warr_overwhelming_blades'), (53385, 'spell_pal_endless_gleam'), (85256, 'spell_pal_endless_gleam'), (231895, 'spell_pal_walk_into_light_wings'), (383328, 'spell_pal_endless_gleam'), (1269383, 'spell_warr_heroic_might'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(24275, 'spell_pal_walk_into_light_hammer'),
(31884, 'spell_pal_walk_into_light_wings'),
(50622, 'spell_warr_overwhelming_blades'),
(53385, 'spell_pal_endless_gleam'),
(85256, 'spell_pal_endless_gleam'),
(231895, 'spell_pal_walk_into_light_wings'),
(383328, 'spell_pal_endless_gleam'),
(445200, 'spell_pal_blessing_of_anshe'),
(446005, 'spell_warr_overwhelming_blades'),
(1269383, 'spell_warr_heroic_might');
