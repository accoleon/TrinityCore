-- Retribution: Art of War 406086 spent by Blade of Justice (Light Within 1261160 wave), Mastery: Highlord's Judgment 383921,
-- Templar Hammerfall 432463 Empyrean Hammers, Execution Sentence 343527 collecting the paladin's damage on its target
-- 343527 has no proc data in DB2: the aura on the enemy procs on the damage it takes (melee swing and ability, ranged attack
-- and ability, harmful ability, spell and periodic), at the hit phase

DELETE FROM `spell_proc` WHERE `SpellId`=343527;
INSERT INTO `spell_proc` (`SpellId`, `ProcFlags`, `SpellTypeMask`, `SpellPhaseMask`, `Chance`) VALUES
(343527, 664232, 1, 2, 100);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (432463, 1261160, 1279408);
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((20271, 'spell_pal_highlords_judgment'), (24275, 'spell_pal_highlords_judgment'), (184575, 'spell_pal_blade_of_justice_art_of_war'), (406957, 'spell_pal_highlords_judgment'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(20271, 'spell_pal_highlords_judgment'),
(24275, 'spell_pal_highlords_judgment'),
(184575, 'spell_pal_blade_of_justice_art_of_war'),
(406957, 'spell_pal_highlords_judgment'),
(432463, 'spell_pal_hammerfall'),
(1261160, 'spell_pal_light_within_wave'),
(1279408, 'spell_pal_highlords_judgment');
