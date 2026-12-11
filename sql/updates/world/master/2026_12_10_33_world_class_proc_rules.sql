-- Class procs limited to their tooltip's spells; Rite of the Hash'ey grants one Rite per proc
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_dk_bind_in_darkness_proc', 'spell_dh_first_in_last_out_proc',
    'spell_dru_ascendant_eclipses_proc', 'spell_dru_forestwalk_proc', 'spell_hun_bloody_frenzy_proc', 'spell_warr_phalanx_proc',
    'spell_warr_best_served_cold_proc', 'spell_warr_burst_of_power_proc', 'spell_item_rite_of_the_hashey');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(440031, 'spell_dk_bind_in_darkness_proc'),
(1266497, 'spell_dh_first_in_last_out_proc'),
(1261564, 'spell_dru_ascendant_eclipses_proc'),
(400129, 'spell_dru_forestwalk_proc'),
(407412, 'spell_hun_bloody_frenzy_proc'),
(1269311, 'spell_warr_phalanx_proc'),
(202560, 'spell_warr_best_served_cold_proc'),
(437118, 'spell_warr_burst_of_power_proc'),
(1297654, 'spell_item_rite_of_the_hashey');
-- Bloody Frenzy 407412 procs on the Bestial Wrath cast (the DB2 helpful-ability flags never see a self-cast)
DELETE FROM `spell_proc` WHERE `SpellId` = 407412;
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
(407412, 0, 9, 0, 0, 0, 0, 0x0, 0x4, 0x0, 0x1, 0x0, 0x0, 0, 0, 0, 0, 0);
