-- Retribution: Art of War 406086 spent by Blade of Justice (Light Within 1261160 wave), Mastery: Highlord's Judgment 383921,
-- Templar Hammerfall 432463 Empyrean Hammers, Execution Sentence 1234189 on the paladin collecting the damage
-- dealt to the enemies of its blast: no proc data in DB2, so it procs on dealt damage (melee and ranged ability, harmful ability,
-- spell and periodic) at the hit phase, that of triggered spells included (AttributesMask 2)

DELETE FROM `spell_proc` WHERE `SpellId` IN (343527, 1234189);
INSERT INTO `spell_proc` (`SpellId`, `ProcFlags`, `SpellTypeMask`, `SpellPhaseMask`, `AttributesMask`, `Chance`) VALUES
(1234189, 332048, 1, 2, 2, 100);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (432463, 1234189, 1261160, 1279408);
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((20271, 'spell_pal_highlords_judgment'), (24275, 'spell_pal_highlords_judgment'), (184575, 'spell_pal_blade_of_justice_art_of_war'), (406957, 'spell_pal_highlords_judgment'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(20271, 'spell_pal_highlords_judgment'),
(24275, 'spell_pal_highlords_judgment'),
(184575, 'spell_pal_blade_of_justice_art_of_war'),
(406957, 'spell_pal_highlords_judgment'),
(432463, 'spell_pal_hammerfall'),
(1234189, 'spell_pal_execution_sentence_gather'),
(1261160, 'spell_pal_light_within_wave'),
(1279408, 'spell_pal_greater_judgment_ret'),
(1279408, 'spell_pal_herald_strikes'),
(1279408, 'spell_pal_highlords_judgment'),
(1279408, 'spell_pal_vengeful_wrath');
