-- Killing Machine (51124): Obliterate (49020) and Frostscythe (207230) consume every stack (Killing Streak, Bonegrinder,
-- Murderous Efficiency); Empower Rune Weapon (47568) grants a stack; the Killing Machine talent (51128) keeps its 4 procs per
-- minute on any auto attack and grants a stack on every auto attack critical strike under Might of the Frozen Wastes
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_dk_killing_machine_consume','spell_dk_empower_rune_weapon_killing_machine','spell_dk_killing_machine_talent');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(49020,'spell_dk_killing_machine_consume'),
(207230,'spell_dk_killing_machine_consume'),
(47568,'spell_dk_empower_rune_weapon_killing_machine'),
(51128,'spell_dk_killing_machine_talent');

