-- Den of Nalorakk (map 2825) trash: targets and timers from stored Mythic Keystone logs (+2 to +25).
-- Magma Totem 248666 casts Searing Magma 1246821 as it appears, not when something
-- attacks it: its aura strikes one player within 60 yd every 0.25 s from then on.
UPDATE `smart_scripts` SET `event_type` = 11, `comment` = 'Magma Totem - On Respawn - Cast ''Searing Magma''' WHERE `entryorguid` = 248666 AND `source_type` = 0 AND `id` = 0 AND `action_type` = 11 AND `action_param1` = 1246821;
-- Earthwhisper Tender 241814 throws Earth Bolt 1241214 at any player within 40 yd, on its threat list or not, also while
-- only the tank has struck it: target_param4 1.
UPDATE `smart_scripts` SET `target_type` = 5, `target_param1` = 40, `target_param4` = 1 WHERE `entryorguid` = 241814 AND `source_type` = 0 AND `action_type` = 11 AND `action_param1` = 1241214;
-- Stormbound Mystic 245139 throws Lightning Bolt 1246687 and Arc Lightning 1297778 at a player other than its top threat;
-- while the tank is alone on the list the bolt goes there: target_type 6, target_param4 1.
UPDATE `smart_scripts` SET `target_type` = 6, `target_param4` = 1 WHERE `entryorguid` = 245139 AND `source_type` = 0 AND `action_type` = 11 AND `action_param1` IN (1246687, 1297778);
-- Spirit of Hunger 245855: Feast of Misery 1238687 repeats after 25.5 to 27.9 s.
UPDATE `smart_scripts` SET `event_param3` = 25500, `event_param4` = 27900 WHERE `entryorguid` = 245855 AND `source_type` = 0 AND `action_type` = 11 AND `action_param1` = 1238687;
-- Avatar of Determination 241869: Glacial Tomb 1241463 repeats after 17 to 21 s and waits for a Pulverize that runs.
UPDATE `smart_scripts` SET `event_param3` = 17000, `event_param4` = 21000 WHERE `entryorguid` = 241869 AND `source_type` = 0 AND `action_type` = 11 AND `action_param1` = 1241463;
-- Grizzled Warbringer 245146: the first Primal Echo 1246957 comes 3.5 to 5.2 s and the first Poison Spear Volley 1246986 9.6 to 12.2 s after the first
-- damage. Of the two before Loa Speaker Nanea (spawns 11000482, 11000486) one begins so and the other's Primal Echo follows 6 s after the first one's,
-- its Volley 6 s after that.
UPDATE `smart_scripts` SET `event_param1` = 3600, `event_param2` = 5300 WHERE `entryorguid` IN (245146, -11000482) AND `source_type` = 0 AND `action_type` = 11 AND `action_param1` = 1246957;
UPDATE `smart_scripts` SET `event_param1` = 9700, `event_param2` = 12000 WHERE `entryorguid` IN (245146, -11000482) AND `source_type` = 0 AND `action_type` = 11 AND `action_param1` = 1246986;
UPDATE `smart_scripts` SET `event_param1` = 9700, `event_param2` = 11300 WHERE `entryorguid` = -11000486 AND `source_type` = 0 AND `action_type` = 11 AND `action_param1` = 1246957;
UPDATE `smart_scripts` SET `event_param1` = 15700, `event_param2` = 17300 WHERE `entryorguid` = -11000486 AND `source_type` = 0 AND `action_type` = 11 AND `action_param1` = 1246986;
