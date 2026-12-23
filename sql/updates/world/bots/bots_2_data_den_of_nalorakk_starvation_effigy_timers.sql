-- Den of Nalorakk: Starvation Effigy 245567 SmartAI timer from the Mythic+ logs (24 stored runs): the first begincast of
-- Insatiable Hunger 1238801 2.0-2.1 s after the summon (69 of 86), the next one 6.0-6.2 s after the last began (54 of 65; its 6 s cast, back to back).

DELETE FROM `smart_scripts` WHERE `entryorguid`=245567 AND `source_type`=0 AND `id`=0 AND `link`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(245567, 0, 0, 0, 2000, 2100, 6000, 6200, 11, 1238801, 1, 'Starvation Effigy - In Combat - Cast \'Insatiable Hunger\' (mythic+ logs: first 2.0-2.1 s after the summon, repeat 6.0-6.2 s)');
