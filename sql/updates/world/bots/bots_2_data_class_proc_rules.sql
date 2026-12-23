-- Class procs limited to their tooltip's spells; Rite of the Hash'ey grants one Rite per proc
-- Bloody Frenzy 407412 procs on the Bestial Wrath cast (the DB2 helpful-ability flags never see a self-cast)

DELETE FROM `spell_proc` WHERE `SpellId`=407412;
INSERT INTO `spell_proc` (`SpellId`, `SpellFamilyName`, `ProcFlags2`, `SpellPhaseMask`) VALUES
(407412, 9, 4, 1);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (202560, 400129, 407412, 437118, 440031, 1261564, 1266497, 1269311, 1297654);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(202560, 'spell_warr_best_served_cold_proc'),
(400129, 'spell_dru_forestwalk_proc'),
(407412, 'spell_hun_bloody_frenzy_proc'),
(437118, 'spell_warr_burst_of_power_proc'),
(440031, 'spell_dk_bind_in_darkness_proc'),
(1261564, 'spell_dru_ascendant_eclipses_proc'),
(1266497, 'spell_dh_first_in_last_out_proc'),
(1269311, 'spell_warr_phalanx_proc'),
(1297654, 'spell_item_rite_of_the_hashey');
