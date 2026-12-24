-- Killing Machine (51124): Obliterate (49020) and Frostscythe (207230) consume every stack (Killing Streak, Bonegrinder,
-- Murderous Efficiency); Empower Rune Weapon (47568) grants a stack; the Killing Machine talent (51128) keeps its 4 procs per
-- minute on any auto attack and grants a stack on every auto attack critical strike under Might of the Frozen Wastes
-- Pillar of Frost (51271): with Frozen Dominion (377226) it summons Remorseless Winter (1233152)
-- and its PvP talent's effects stay off without the talent
-- Reaper's Mark (439843): with Grim Reaper (434905) a Frost Death Knight's initial strike grants Killing Machine
-- Obliterate's Physical hits (222024, 66198, 325461): under Killing Machine they deal Frost with the Frost hits' modifiers

DELETE FROM `spell_script_names` WHERE `spell_id` IN (47568, 51128, 66198, 207230, 222024, 325461);
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((51271, 'spell_dk_pillar_of_frost_cold_embrace'), (49020, 'spell_dk_killing_machine_consume'), (51271, 'spell_dk_pillar_of_frost_frozen_dominion'), (439843, 'spell_dk_grim_reaper_killing_machine'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(47568, 'spell_dk_empower_rune_weapon_killing_machine'),
(49020, 'spell_dk_killing_machine_consume'),
(51128, 'spell_dk_killing_machine_talent'),
(51271, 'spell_dk_pillar_of_frost_cold_embrace'),
(51271, 'spell_dk_pillar_of_frost_frozen_dominion'),
(66198, 'spell_dk_obliterate_physical_frost'),
(207230, 'spell_dk_killing_machine_consume'),
(207230, 'spell_dk_obliterate_exterminate'),
(222024, 'spell_dk_obliterate_physical_frost'),
(325461, 'spell_dk_obliterate_physical_frost'),
(439843, 'spell_dk_grim_reaper_killing_machine');
