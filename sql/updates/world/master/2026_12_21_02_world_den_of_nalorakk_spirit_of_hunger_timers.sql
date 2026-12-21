-- Den of Nalorakk: Spirit of Hunger 245855 SmartAI timers from the Mythic+ logs (24 stored runs, 33 Spirit pulls).
-- Starvation Effigy 1238760: the first begincast 3.4-4.3 s after a taunt on the Spirit (every pull with a taunt first), at
-- most 4.3 s after the first melee hit on it; the repeat 24.3-26.6 s (p25-p75, median 25.5, one Spirit's own casts).
-- Feast of Misery 1238687: the first begincast 3.6-5.2 s after the first Effigy begincast (median 3.6), i.e. about 8 s after
-- aggro; the repeat 23.9-26.7 s (p25-p75, median 25.5).
UPDATE `smart_scripts` SET `event_param1`=3500,`event_param2`=4500,`event_param3`=24000,`event_param4`=27000,
    `comment`='Spirit of Hunger - In Combat - Cast ''Starvation Effigy'' (mythic+ logs: first 3.4-4.3 s after aggro, repeat 24.3-26.6 s)'
    WHERE `entryorguid`=245855 AND `source_type`=0 AND `id`=1 AND `action_param1`=1238760;
UPDATE `smart_scripts` SET `event_param1`=7500,`event_param2`=8500,`event_param3`=24000,`event_param4`=27000,
    `comment`='Spirit of Hunger - In Combat - Cast ''Feast of Misery'' (mythic+ logs: first 3.6-5.2 s after the first Effigy, repeat 23.9-26.7 s)'
    WHERE `entryorguid`=245855 AND `source_type`=0 AND `id`=0 AND `action_param1`=1238687;
