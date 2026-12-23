-- Den of Nalorakk timers from stored Mythic Keystone logs. Terra Rumbler 241911: Rumbling Ward 1296518 repeats 18.2 s after its start.
-- Grizzled Warbringer 245146: the first Primal Echo 1246957 comes 3 to 7 s and the first Poison Spear Volley 1246986 9 to 13 s into the fight.

DELETE FROM `smart_scripts` WHERE `entryorguid`=241911 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(241911, 0, 0, 0, 4900, 9600, 18200, 18600, 11, 1296518, 1, 'Terra Rumbler - In Combat - Cast \'Rumbling Ward\' (mythic+ logs n 463 casts/60 units; mdt,db2,wcl,wowhead)');
