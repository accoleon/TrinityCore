-- Den of Nalorakk timers from stored Mythic Keystone logs. Terra Rumbler 241911: Rumbling Ward 1296518 repeats 18.2 s after its start.
-- Grizzled Warbringer 245146: the first Primal Echo 1246957 comes 3 to 7 s and the first Poison Spear Volley 1246986 9 to 13 s into the fight.
UPDATE `smart_scripts` SET `event_param3` = 18200, `event_param4` = 18600 WHERE `entryorguid` = 241911 AND `source_type` = 0 AND `action_type` = 11 AND `action_param1` = 1296518;
UPDATE `smart_scripts` SET `event_param1` = 3700, `event_param2` = 7300 WHERE `entryorguid` = 245146 AND `source_type` = 0 AND `action_type` = 11 AND `action_param1` = 1246957;
UPDATE `smart_scripts` SET `event_param1` = 9000, `event_param2` = 13000 WHERE `entryorguid` = 245146 AND `source_type` = 0 AND `action_type` = 11 AND `action_param1` = 1246986;
