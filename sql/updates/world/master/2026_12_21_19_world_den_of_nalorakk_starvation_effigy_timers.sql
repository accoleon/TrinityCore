-- Den of Nalorakk: Starvation Effigy 245567 SmartAI timer from the Mythic+ logs (24 stored runs): the first begincast of
-- Insatiable Hunger 1238801 2.0-2.1 s after the summon (69 of 86), the next one 6.0-6.2 s after the last began (54 of 65; its 6 s cast, back to back).
UPDATE `smart_scripts` SET `event_param1`=2000,`event_param2`=2100,`event_param3`=6000,`event_param4`=6200,
    `comment`='Starvation Effigy - In Combat - Cast ''Insatiable Hunger'' (mythic+ logs: first 2.0-2.1 s after the summon, repeat 6.0-6.2 s)'
    WHERE `entryorguid`=245567 AND `source_type`=0 AND `id`=0 AND `action_param1`=1238801;
