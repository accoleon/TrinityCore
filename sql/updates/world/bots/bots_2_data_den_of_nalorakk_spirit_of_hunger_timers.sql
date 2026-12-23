-- Den of Nalorakk: Spirit of Hunger 245855 SmartAI timers from the Mythic+ logs (24 stored runs, 33 Spirit pulls).
-- Starvation Effigy 1238760: the first begincast 3.4-4.3 s after a taunt on the Spirit (every pull with a taunt first), at
-- most 4.3 s after the first melee hit on it; the repeat 24.3-26.6 s (p25-p75, median 25.5, one Spirit's own casts).
-- Feast of Misery 1238687: the first begincast 3.6-5.2 s after the first Effigy begincast (median 3.6), i.e. about 8 s after
-- aggro; the repeat 23.9-26.7 s (p25-p75, median 25.5).

DELETE FROM `smart_scripts` WHERE `entryorguid`=245855 AND `source_type`=0 AND `id`=1 AND `link`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(245855, 0, 1, 0, 3500, 4500, 24000, 27000, 11, 1238760, 1, 'Spirit of Hunger - In Combat - Cast \'Starvation Effigy\' (mythic+ logs: first 3.4-4.3 s after aggro, repeat 24.3-26.6 s)');
