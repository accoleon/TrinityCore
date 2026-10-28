-- Quest 14293 "Save Krennan Aranas" (Gilneas, Worgen starter): the scripts in
-- gilneas_chapter_1.cpp (ported from RoleplayCore's zone_gilneas_city1.cpp).
--   35550 King Genn Greymane: on accept, casts 68232 Forcecast Summon Greymane's Horse at the player
--   35905 King Greymane's Horse: the two waypoint legs and the eject at Lord Godfrey
--   35907 Krennan Aranas (rescued): boards the horse's second seat (84275)
--   68219 Rescue Krennan: the range rule, the rider's credit and the tree Krennan's despawn
-- 35905's VehicleId is not set here: no sourced value exists (see the item's hand-back).
UPDATE `creature_template` SET `ScriptName` = 'npc_king_genn_greymane_save_krennan' WHERE `entry` = 35550;
UPDATE `creature_template` SET `ScriptName` = 'npc_king_greymanes_horse' WHERE `entry` = 35905;
UPDATE `creature_template` SET `ScriptName` = 'npc_krennan_aranas_rescued' WHERE `entry` = 35907;

DELETE FROM `spell_script_names` WHERE `spell_id` = 68219 AND `ScriptName` = 'spell_gilneas_rescue_krennan';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES (68219, 'spell_gilneas_rescue_krennan');
