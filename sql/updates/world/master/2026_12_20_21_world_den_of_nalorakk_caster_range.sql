-- Den of Nalorakk (map 2825): the random-player casts pick a player within the spell's range (target_param1 = maxDist):
-- Keen-Eyed Striker 241816/245752 Razor Dive 1238440 (Extended Range, 50 yd) and Earthwhisper Tender 241814 Earth Bolt
-- 1241214 (Long Range, 40 yd). A striker or tender dragged by a member who tagged it otherwise keeps choosing a player
-- 80-200 yd away and its cast is refused for line of sight on every update until it reaches the party.
UPDATE `smart_scripts` SET `target_param1`=50 WHERE `entryorguid` IN (241816,245752) AND `source_type`=0 AND `id`=0 AND `action_type`=11 AND `action_param1`=1238440;
-- Earth Bolt: the reference (Warcraft Logs Mythic+, 1534 casts by 203 Tenders) repeats it every 2.5-4.7 s (median 3.6 s;
-- the longer gaps are interrupt lockouts), not 2.5-9 s.
UPDATE `smart_scripts` SET `target_param1`=40, `event_param3`=2500, `event_param4`=4700 WHERE `entryorguid`=241814 AND `source_type`=0 AND `id`=0 AND `action_type`=11 AND `action_param1`=1241214;
