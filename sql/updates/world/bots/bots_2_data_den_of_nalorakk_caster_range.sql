-- Den of Nalorakk (map 2825): the random-player casts pick a player within the spell's range (target_param1 = maxDist):
-- Keen-Eyed Striker 241816/245752 Razor Dive 1238440 (Extended Range, 50 yd) and Earthwhisper Tender 241814 Earth Bolt
-- 1241214 (Long Range, 40 yd). A striker or tender dragged by a member who tagged it otherwise keeps choosing a player
-- 80-200 yd away and its cast is refused for line of sight on every update until it reaches the party.
-- Earth Bolt: the reference (Warcraft Logs Mythic+, 1534 casts by 203 Tenders) repeats it every 2.5-4.7 s (median 3.6 s;
-- the longer gaps are interrupt lockouts), not 2.5-9 s.

DELETE FROM `smart_scripts` WHERE `entryorguid`=245752 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`, `target_type`, `target_param1`, `target_param2`, `comment`) VALUES
(245752, 0, 0, 0, 9000, 20000, 23000, 11, 1238440, 6, 50, 1, 'Keen-Eyed Striker - In Combat - Cast \'Razor Dive\' (mythic+ logs n 6 casts/2 units; db2,wcl,wowhead; edited)');
