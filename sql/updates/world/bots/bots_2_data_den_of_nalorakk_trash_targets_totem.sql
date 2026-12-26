-- Den of Nalorakk (map 2825) trash: targets and timers from stored Mythic Keystone logs (+2 to +25).
-- Magma Totem 248666 casts Searing Magma 1246821 as it appears, not when something
-- attacks it: its aura strikes one player within 60 yd every 0.25 s from then on,
-- never one of the last two it struck (the scripts of 1246821 and 1246825).
-- Earthwhisper Tender 241814 throws Earth Bolt 1241214 at any player within 40 yd, on its threat list or not, also while
-- only the tank has struck it: target_param4 1.
-- Stormbound Mystic 245139 throws Lightning Bolt 1246687 and Arc Lightning 1297778 at a player other than its top threat;
-- while the tank is alone on the list the bolt goes there: target_type 6, target_param4 1.
-- Spirit of Hunger 245855: Feast of Misery 1238687 repeats after 25.5 to 27.9 s.
-- Avatar of Determination 241869: Glacial Tomb 1241463 repeats after 17 to 21 s and waits for a Pulverize that runs.
-- Grizzled Warbringer 245146: the first Primal Echo 1246957 comes 3.5 to 5.2 s and the first Poison Spear Volley 1246986 9.6 to 12.2 s after the first
-- damage. Of the two before Loa Speaker Nanea (spawns 11000482, 11000486) one begins so and the other's Primal Echo follows 6 s after the first one's,
-- its Volley 6 s after that.

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (245139, 248666);
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `link`=0 AND (`entryorguid`, `id`) IN ((-11000486, 0), (-11000486, 1), (-11000482, 0), (-11000482, 1), (241814, 1), (241869, 1), (245146, 0), (245146, 1), (245855, 0));
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_param1`, `target_param2`, `target_param4`, `comment`) VALUES
(-11000486, 0, 0, 0, 0, 9700, 11300, 23000, 23100, 11, 1246957, 0, 1, 0, 0, 0, 'Grizzled Warbringer - In Combat - Cast \'Primal Echo\' (mythic+ logs n 288 casts/90 units; mdt,littlewigs,db2,wcl)'),
(-11000486, 0, 1, 0, 0, 15700, 17300, 23000, 23100, 11, 1246986, 0, 1, 0, 0, 0, 'Grizzled Warbringer - In Combat - Cast \'Poison Spear Volley\' (mythic+ logs n 261 casts/77 units; mdt,db2,wcl)'),
(-11000482, 0, 0, 0, 0, 3600, 5300, 23000, 23100, 11, 1246957, 0, 1, 0, 0, 0, 'Grizzled Warbringer - In Combat - Cast \'Primal Echo\' (mythic+ logs n 288 casts/90 units; mdt,littlewigs,db2,wcl)'),
(-11000482, 0, 1, 0, 0, 9700, 12000, 23000, 23100, 11, 1246986, 0, 1, 0, 0, 0, 'Grizzled Warbringer - In Combat - Cast \'Poison Spear Volley\' (mythic+ logs n 261 casts/77 units; mdt,db2,wcl)'),
(241814, 0, 1, 0, 0, 0, 0, 2500, 3400, 11, 1241214, 4096, 5, 40, 0, 1, 'Earthwhisper Tender - In Combat - Cast \'Earth Bolt\' (cast checks)'),
(241869, 0, 1, 0, 0, 5800, 10600, 17000, 21000, 11, 1241463, 0, 1, 0, 0, 0, 'Avatar of Determination - In Combat - Cast \'Glacial Tomb\' (mythic+ logs n 246 casts/57 units; mdt,db2,wcl,wowhead)'),
(245139, 0, 0, 0, 0, 4000, 13000, 21000, 26000, 11, 1297778, 4096, 6, 0, 1, 1, 'Stormbound Mystic - In Combat - Cast \'Arc Lightning\' (cast checks)'),
(245139, 0, 1, 0, 0, 0, 0, 2500, 3400, 11, 1246687, 4096, 6, 0, 0, 1, 'Stormbound Mystic - In Combat - Cast \'Lightning Bolt\' (cast checks)'),
(245146, 0, 0, 0, 0, 3600, 5300, 23000, 23500, 11, 1246957, 0, 1, 0, 0, 0, 'Grizzled Warbringer - In Combat - Cast \'Primal Echo\' (mythic+ logs n 288 casts/90 units; mdt,littlewigs,db2,wcl)'),
(245146, 0, 1, 0, 0, 9700, 12000, 18200, 23500, 11, 1246986, 0, 1, 0, 0, 0, 'Grizzled Warbringer - In Combat - Cast \'Poison Spear Volley\' (mythic+ logs n 261 casts/77 units; mdt,db2,wcl)'),
(245855, 0, 0, 0, 0, 7500, 8500, 25500, 27900, 11, 1238687, 0, 1, 0, 0, 0, 'Spirit of Hunger - In Combat - Cast \'Feast of Misery\' (mythic+ logs: first 3.6-5.2 s after the first Effigy, repeat 23.9-26.7 s)'),
(248666, 0, 0, 0, 11, 0, 0, 0, 0, 11, 1246821, 0, 1, 0, 0, 0, 'Magma Totem - On Respawn - Cast \'Searing Magma\'');

DELETE FROM `spell_script_names` WHERE `spell_id` IN (1246821, 1246825);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1246821, 'spell_den_of_nalorakk_searing_magma_aura'),
(1246825, 'spell_den_of_nalorakk_searing_magma_strike');
