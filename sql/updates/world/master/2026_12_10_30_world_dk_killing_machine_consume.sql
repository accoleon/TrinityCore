-- Killing Machine (51124): Obliterate (49020) and Frostscythe (207230) consume every stack (Killing Streak, Bonegrinder,
-- Murderous Efficiency); Empower Rune Weapon (47568) grants a stack; the Killing Machine talent (51128) keeps its 4 procs per
-- minute on any auto attack and grants a stack on every auto attack critical strike under Might of the Frozen Wastes
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_dk_killing_machine_consume','spell_dk_empower_rune_weapon_killing_machine','spell_dk_killing_machine_talent');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(49020,'spell_dk_killing_machine_consume'),
(207230,'spell_dk_killing_machine_consume'),
(47568,'spell_dk_empower_rune_weapon_killing_machine'),
(51128,'spell_dk_killing_machine_talent');


-- Pillar of Frost (51271): with Frozen Dominion (377226) it summons Remorseless Winter (1233152)
DELETE FROM `spell_script_names` WHERE `ScriptName` = 'spell_dk_pillar_of_frost_frozen_dominion';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(51271,'spell_dk_pillar_of_frost_frozen_dominion');

-- Reaper's Mark (439843): with Grim Reaper (434905) a Frost Death Knight's initial strike grants Killing Machine
DELETE FROM `spell_script_names` WHERE `ScriptName` = 'spell_dk_grim_reaper_killing_machine';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(439843,'spell_dk_grim_reaper_killing_machine');

-- Obliterate's Physical hits (222024, 66198, 325461): under Killing Machine they deal Frost with the Frost hits' modifiers
DELETE FROM `spell_script_names` WHERE `ScriptName` = 'spell_dk_obliterate_physical_frost';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(222024,'spell_dk_obliterate_physical_frost'),
(66198,'spell_dk_obliterate_physical_frost'),
(325461,'spell_dk_obliterate_physical_frost');
