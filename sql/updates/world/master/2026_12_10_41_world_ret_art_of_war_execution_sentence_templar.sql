-- Retribution: Art of War 406086 spent by Blade of Justice (Light Within 1261160 wave), Mastery: Highlord's Judgment 383921,
-- Templar Hammerfall 432463 Empyrean Hammers, Execution Sentence 343527 collecting the paladin's damage on its target
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_pal_blade_of_justice_art_of_war', 'spell_pal_light_within_wave', 'spell_pal_highlords_judgment', 'spell_pal_hammerfall');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(184575, 'spell_pal_blade_of_justice_art_of_war'),
(1261160, 'spell_pal_light_within_wave'),
(20271, 'spell_pal_highlords_judgment'),
(406957, 'spell_pal_highlords_judgment'),
(24275, 'spell_pal_highlords_judgment'),
(1279408, 'spell_pal_highlords_judgment'),
(432463, 'spell_pal_hammerfall');

-- 343527 has no proc data in DB2: the aura on the enemy procs on the damage it takes (melee swing and ability, ranged attack
-- and ability, harmful ability, spell and periodic), at the hit phase
DELETE FROM `spell_proc` WHERE `SpellId` = 343527;
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
(343527, 0, 0, 0, 0, 0, 0, 0x000A22A8, 0, 0x1, 0x2, 0, 0, 0, 0, 100, 0, 0);
