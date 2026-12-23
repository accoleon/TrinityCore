-- Den of Nalorakk, the stretch between The Hoardmonger and Nalorakk: spawn points, two patrols, melee and cast timers as on retail Mythic+.
-- Spawn points: x and y are the units' first own positions in the pooled retail runs, z is the navmesh floor there. The Bonded
-- Beasttamer pack 11000642-11000645 stands on the causeway (z -27), not on the disconnected floor under it (z -40).
-- Ruthless Totemcaller
-- Loyal Saberfang
-- Bonded Beasttamer
-- Earthwhisper Tender
-- Thornclaw Gatherer
-- Territorial Matriarch
-- Curious Yearling
-- Keen-Eyed Striker
-- Frostfang
-- Avatar of Determination
-- Terra Rumbler
-- Glacial Revenant
-- Frigid Mauler
-- Patrols: the Glacial Revenant pair 12195069/12195070 walks side by side between the bridge and the slope, the Avatar of Determination 12195065
-- between the bridge and the western ledge. Both walk back the way they came (path flag 1).
-- The follower keeps to the leader's east side both ways: its angle flips at the path's end nodes 1 and 8.
-- Ruthless Totemcaller: it swings both weapons (off hand half the main hand), so its DamageModifier is the main hand's.
-- Normal and Heroic (the DifficultyID 0 row) get both weapons too, with no logged swing to size them with: the melee damage per
-- second stays that of one weapon at DamageModifier 1, so 1 / 1.5 with the off hand's half.
-- Grizzled Warbringer's rider 245148: no auto attack of its own (StaticFlags4 0x200), the vehicle orders its Melee 1311572 (6 yd,
-- 100% weapon damage) at the vehicle's victim every 2 s.
-- Cast timers: first cast and repeat after the engage, the 10th to 90th percentile of the retail casts.
-- Pulverize
-- Glacial Tomb
-- Frigid Roar
-- Cryo Surge
-- Rumbling Ward
-- Lightning Bolt
-- Arc Lightning
-- Magma Totem
-- Shoot
-- Bestial Wrath
-- Reposition
-- Primal Echo
-- Poison Spear Volley
-- Earth Bolt
-- Healing Breeze
-- Razor Dive
-- Arc Lightning picks a random player (15 of its 16 completed retail casts hit another player than the tank).

DELETE FROM `creature` WHERE `guid` IN (12195000, 12195001, 12195002, 12195003, 12195004, 12195005, 12195006, 12195007, 12195008, 12195010, 12195011, 12195012, 12195013, 12195016, 12195020, 12195021, 12195023, 12195028, 12195034, 12195035, 12195043, 12195047, 12195048, 12195049, 12195065, 12195066, 12195067, 12195069, 12195070, 12195074, 12195084, 12195089, 12195090, 12195092);
INSERT INTO `creature` (`guid`, `id`, `map`, `spawnDifficulties`, `position_x`, `position_y`, `position_z`, `spawntimesecs`, `MovementType`) VALUES
(12195000, 241814, 2825, '1,2,8,23,205', 4182.6, -5478.8, 74.4, 7200, 0),
(12195001, 241814, 2825, '1,2,8,23,205', 4187, -5485, 73.45, 7200, 0),
(12195002, 241813, 2825, '1,2,8,23,205', 4188.9, -5480.5, 73.71, 7200, 0),
(12195003, 241808, 2825, '1,2,8,23,205', 4199.9, -5462.6, 75.53, 7200, 0),
(12195004, 241809, 2825, '1,2,8,23,205', 4199.5, -5460.4, 76.08, 7200, 0),
(12195005, 241809, 2825, '1,2,8,23,205', 4196.4, -5457.8, 77.57, 7200, 0),
(12195006, 241809, 2825, '1,2,8,23,205', 4202.4, -5456.7, 76.16, 7200, 0),
(12195007, 241809, 2825, '1,2,8,23,205', 4196.9, -5462.2, 76.24, 7200, 0),
(12195008, 241808, 2825, '1,2,8,23,205', 4219.6, -5491.6, 70.61, 7200, 0),
(12195010, 241809, 2825, '1,2,8,23,205', 4215, -5487.4, 71.49, 7200, 0),
(12195011, 241809, 2825, '1,2,8,23,205', 4215.9, -5489.8, 71.3, 7200, 0),
(12195012, 241809, 2825, '1,2,8,23,205', 4216.8, -5484.7, 71.57, 7200, 0),
(12195013, 241809, 2825, '1,2,8,23,205', 4219.9, -5485.2, 71.38, 7200, 0),
(12195016, 241813, 2825, '1,2,8,23,205', 4228.8, -5457.3, 73.63, 7200, 0),
(12195020, 241813, 2825, '1,2,8,23,205', 4263, -5455.1, 74.22, 7200, 0),
(12195021, 241813, 2825, '1,2,8,23,205', 4260.9, -5461, 73.36, 7200, 0),
(12195023, 241809, 2825, '1,2,8,23,205', 4252.1, -5645.4, 72.56, 7200, 0),
(12195028, 241816, 2825, '1,2,8,23,205', 4251.2, -5492.5, 68.6, 7200, 0),
(12195034, 241809, 2825, '1,2,8,23,205', 4280.4, -5618, 73, 7200, 0),
(12195035, 241809, 2825, '1,2,8,23,205', 4273.2, -5615.5, 73.19, 7200, 0),
(12195043, 241809, 2825, '1,2,8,23,205', 4310.3, -5602.9, 73.2, 7200, 0),
(12195047, 241874, 2825, '1,2,8,23,205', 4335.9, -5636.5, 73.44, 7200, 0),
(12195048, 241874, 2825, '1,2,8,23,205', 4336.8, -5641.3, 73.53, 7200, 0),
(12195049, 241874, 2825, '1,2,8,23,205', 4337.8, -5638.6, 73.63, 7200, 0),
(12195065, 241869, 2825, '1,2,8,23,205', 4478.2, -5497.8, 97.16, 7200, 2),
(12195066, 241911, 2825, '1,2,8,23,205', 4509.5, -5476.5, 99.78, 7200, 0),
(12195067, 241876, 2825, '1,2,8,23,205', 4512.5, -5488.5, 102.11, 7200, 0),
(12195069, 241876, 2825, '1,2,8,23,205', 4453.5, -5487, 97.31, 7200, 2),
(12195070, 241876, 2825, '1,2,8,23,205', 4457.5, -5487, 97.02, 7200, 0),
(12195074, 241911, 2825, '1,2,8,23,205', 4517.8, -5406.8, 83.56, 7200, 0),
(12195084, 241911, 2825, '1,2,8,23,205', 4513.6, -5340.6, 79.78, 7200, 0),
(12195089, 241813, 2825, '1,2,8,23,205', 4262.4, -5437.4, 76.92, 7200, 0),
(12195090, 241813, 2825, '1,2,8,23,205', 4260.6, -5431.4, 78.23, 7200, 0),
(12195092, 241872, 2825, '1,2,8,23,205', 4504.2, -5540.9, 100.4, 7200, 0);
UPDATE `creature` SET `position_x`=4740.8, `position_y`=-4886, `position_z`=-27.42, `orientation`=3.2 WHERE `guid`=11000642;
UPDATE `creature` SET `position_x`=4740.2, `position_y`=-4882.5, `position_z`=-27.36, `orientation`=3.2 WHERE `guid`=11000643;
UPDATE `creature` SET `position_x`=4738.8, `position_y`=-4874.9, `position_z`=-27.46, `orientation`=3.2 WHERE `guid`=11000644;
UPDATE `creature` SET `position_x`=4740.4, `position_y`=-4879.3, `position_z`=-27.43, `orientation`=3.2 WHERE `guid`=11000645;

DELETE FROM `creature_addon` WHERE `guid` IN (12195065, 12195069);
INSERT INTO `creature_addon` (`guid`, `PathId`) VALUES
(12195065, 24186900),
(12195069, 24187600);

DELETE FROM `creature_formations` WHERE `memberGUID` IN (12195069, 12195070);
INSERT INTO `creature_formations` (`leaderGUID`, `memberGUID`, `dist`, `angle`, `groupAI`, `point_1`, `point_2`) VALUES
(12195069, 12195069, 0, 0, 515, 0, 0),
(12195069, 12195070, 4, 270, 515, 1, 8);

UPDATE `creature_template` SET `AIName`='SmartAI', `flags_extra`=2048 WHERE `entry`=245143;

UPDATE `creature_template_difficulty` SET `DamageModifier`=0.6667, `LootID`=245143, `GoldMin`=2500, `GoldMax`=5000 WHERE `Entry`=245143 AND `DifficultyID`=0;
UPDATE `creature_template_difficulty` SET `StaticFlags4`=512 WHERE `Entry`=245148 AND `DifficultyID`=0;

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (241816, 245143);
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `link`=0 AND (`entryorguid`, `id`) IN ((241869, 0), (241876, 0), (245145, 1), (245145, 2), (245146, 2));
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`, `action_param3`, `target_type`, `target_param1`, `target_param2`, `comment`) VALUES
(241816, 0, 0, 0, 4200, 12400, 20600, 23100, 11, 1238440, 0, 6, 50, 1, 'Keen-Eyed Striker - In Combat - Cast \'Razor Dive\' (mythic+ logs n 625 casts/176 units; db2,wcl,wowhead)'),
(241869, 0, 0, 0, 11900, 16200, 28300, 30500, 11, 1240280, 0, 1, 0, 0, 'Avatar of Determination - In Combat - Cast \'Pulverize\' (mythic+ logs n 164 casts/57 units; mdt,db2,wcl,wowhead)'),
(241876, 0, 0, 0, 3800, 10600, 19400, 21800, 11, 1239860, 0, 6, 0, 0, 'Glacial Revenant - In Combat - Cast \'Cryo Surge\' (mythic+ logs n 327 casts/82 units; mdt,littlewigs,db2,wcl,wowhead)'),
(245143, 0, 0, 0, 4600, 9200, 15800, 16200, 11, 1246820, 0, 1, 0, 0, 'Ruthless Totemcaller - In Combat - Cast \'Magma Totem\' (mythic+ logs n 372 casts/94 units; mdt,db2,wcl,wowhead)'),
(245145, 0, 1, 0, 6400, 9500, 25200, 27900, 11, 1246860, 0, 1, 0, 0, 'Bonded Beasttamer - In Combat - Cast \'Bestial Wrath\' (mythic+ logs n 386 casts/100 units; db2,wcl,wowhead)'),
(245145, 0, 2, 0, 13000, 40000, 23000, 29000, 11, 1266207, 0, 5, 0, 0, 'Bonded Beasttamer - In Combat - Cast \'Reposition\' (mythic+ logs n 83 casts/72 units; mdt,db2,wcl,wowhead)'),
(245146, 0, 2, 0, 2000, 2000, 2000, 2000, 86, 1311572, 29, 2, 0, 0, 'Grizzled Warbringer - In Combat - Rider Casts \'Melee\' on Victim');

DELETE FROM `waypoint_path` WHERE `PathId` IN (24186900, 24187600);
INSERT INTO `waypoint_path` (`PathId`, `Flags`, `Comment`) VALUES
(24186900, 1, 'Avatar of Determination - Patrol'),
(24187600, 1, 'Glacial Revenant - Patrol');

DELETE FROM `waypoint_path_node` WHERE `PathId` IN (24186900, 24187600);
INSERT INTO `waypoint_path_node` (`PathId`, `NodeId`, `PositionX`, `PositionY`, `PositionZ`, `Delay`) VALUES
(24186900, 1, 4474, -5449, 99.73, 0),
(24186900, 2, 4480, -5470, 97.36, 0),
(24186900, 3, 4482.5, -5488, 97.62, 0),
(24186900, 4, 4478.2, -5497.8, 97.16, 0),
(24186900, 5, 4474, -5508, 97.83, 0),
(24186900, 6, 4460, -5512.5, 98.18, 0),
(24187600, 1, 4453.5, -5487, 97.31, 10000),
(24187600, 2, 4459.2, -5476, 96.43, 0),
(24187600, 3, 4461.8, -5468.4, 96.21, 0),
(24187600, 4, 4466.5, -5460, 96.72, 0),
(24187600, 5, 4469.5, -5452, 99.04, 0),
(24187600, 6, 4472.6, -5436, 99.7, 0),
(24187600, 7, 4474.3, -5427.8, 96.26, 0),
(24187600, 8, 4475.5, -5419, 92.52, 5000);
