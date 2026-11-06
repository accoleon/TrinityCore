-- 14222 "Last Stand" (Light's Dawn Cathedral, map 654, phase 179): the Northgate Rebels 41015 hold the Frenzied
-- Stalkers 35627 beside their spawns instead of clearing the near group, so a player finds the stalkers near
-- Lord Darius Crowley 35566 (-1619.57, 1498.06).
--
-- Before this file (slice scan, no player within 88 yd): the 12 rebels' SAI (attack the closest stalker within
-- 40 yd) ganged up on the near stalkers and killed 9 of 11 alive within 21 s; the next 6 samples held 5 alive.
--
-- 1. The 7 rebels 2026_11_04_02 added from Wowhead map points stood inside the near stalker cluster; drop them and
--    keep the 5 TDB rebels. Their spots already pair each one with the stalkers beside it (2D distance from the
--    rebel spawn to the 35627 spawns):
--      377441 (-1605.4,1533.2): 377431 2.7, 377460 2.9, 377455 7.4
--      377442 (-1594.2,1537.4): 377451 1.8, 377439 3.7, 377460 9.1
--      377437 (-1587.6,1537.8): 377449 3.0, 377451 4.8
--      377429 (-1579.3,1546.2): 377445 3.6, 377454 4.5
--      377443 (-1593.6,1524.2): 377452 8.9
--    so the TDB positions are kept; 377447/377448/377446/377457/377450 (28-62 yd from Crowley) stand free.
DELETE `ca` FROM `creature_addon` `ca` JOIN `creature` `c` ON `c`.`guid`=`ca`.`guid`
  WHERE `c`.`id`=41015 AND `c`.`map`=654 AND `c`.`guid` NOT IN (377429,377437,377441,377442,377443);
DELETE FROM `creature` WHERE `id`=41015 AND `map`=654 AND `guid` NOT IN (377429,377437,377441,377442,377443);

-- 2. Both entries get a C++ AI (gilneas_chapter_1.cpp) that drops damage from an attacker not controlled by a
--    player, the retail pattern of Hold the Line (npc_prince_liam_greymane_duskhaven). The rebel engages only an
--    alive stalker within 10 yd of its own spawn (was SAI 41015 id 0: closest within 40 yd); the stalker keeps
--    its 30% Enrage 8599 and emote (was SAI 35627 id 0/1, now in npc_frenzied_stalker_last_stand).
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (35627,41015) AND `source_type`=0;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_frenzied_stalker_last_stand' WHERE `entry`=35627;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_northgate_rebel_last_stand' WHERE `entry`=41015;
