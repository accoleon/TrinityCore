-- Den of Nalorakk, the stretch between The Hoardmonger and Nalorakk: spawn points, two patrols, melee and cast timers as on retail Mythic+.

-- Spawn points: x and y are the units' first own positions in the pooled retail runs, z is the navmesh floor there. The Bonded
-- Beasttamer pack 11000642-11000645 stands on the causeway (z -27), not on the disconnected floor under it (z -40).
UPDATE `creature` SET `position_x`=4740.8, `position_y`=-4886.0, `position_z`=-27.42 WHERE `guid`=11000642 AND `map`=2825; -- Ruthless Totemcaller
UPDATE `creature` SET `position_x`=4740.2, `position_y`=-4882.5, `position_z`=-27.36 WHERE `guid`=11000643 AND `map`=2825; -- Loyal Saberfang
UPDATE `creature` SET `position_x`=4738.8, `position_y`=-4874.9, `position_z`=-27.46 WHERE `guid`=11000644 AND `map`=2825; -- Ruthless Totemcaller
UPDATE `creature` SET `position_x`=4740.4, `position_y`=-4879.3, `position_z`=-27.43 WHERE `guid`=11000645 AND `map`=2825; -- Bonded Beasttamer
UPDATE `creature` SET `position_x`=4182.6, `position_y`=-5478.8, `position_z`=74.40 WHERE `guid`=12195000 AND `map`=2825; -- Earthwhisper Tender
UPDATE `creature` SET `position_x`=4187.0, `position_y`=-5485.0, `position_z`=73.45 WHERE `guid`=12195001 AND `map`=2825; -- Earthwhisper Tender
UPDATE `creature` SET `position_x`=4188.9, `position_y`=-5480.5, `position_z`=73.71 WHERE `guid`=12195002 AND `map`=2825; -- Thornclaw Gatherer
UPDATE `creature` SET `position_x`=4199.9, `position_y`=-5462.6, `position_z`=75.53 WHERE `guid`=12195003 AND `map`=2825; -- Territorial Matriarch
UPDATE `creature` SET `position_x`=4199.5, `position_y`=-5460.4, `position_z`=76.08 WHERE `guid`=12195004 AND `map`=2825; -- Curious Yearling
UPDATE `creature` SET `position_x`=4196.4, `position_y`=-5457.8, `position_z`=77.57 WHERE `guid`=12195005 AND `map`=2825; -- Curious Yearling
UPDATE `creature` SET `position_x`=4202.4, `position_y`=-5456.7, `position_z`=76.16 WHERE `guid`=12195006 AND `map`=2825; -- Curious Yearling
UPDATE `creature` SET `position_x`=4196.9, `position_y`=-5462.2, `position_z`=76.24 WHERE `guid`=12195007 AND `map`=2825; -- Curious Yearling
UPDATE `creature` SET `position_x`=4219.6, `position_y`=-5491.6, `position_z`=70.61 WHERE `guid`=12195008 AND `map`=2825; -- Territorial Matriarch
UPDATE `creature` SET `position_x`=4215.0, `position_y`=-5487.4, `position_z`=71.49 WHERE `guid`=12195010 AND `map`=2825; -- Curious Yearling
UPDATE `creature` SET `position_x`=4215.9, `position_y`=-5489.8, `position_z`=71.30 WHERE `guid`=12195011 AND `map`=2825; -- Curious Yearling
UPDATE `creature` SET `position_x`=4216.8, `position_y`=-5484.7, `position_z`=71.57 WHERE `guid`=12195012 AND `map`=2825; -- Curious Yearling
UPDATE `creature` SET `position_x`=4219.9, `position_y`=-5485.2, `position_z`=71.38 WHERE `guid`=12195013 AND `map`=2825; -- Curious Yearling
UPDATE `creature` SET `position_x`=4228.8, `position_y`=-5457.3, `position_z`=73.63 WHERE `guid`=12195016 AND `map`=2825; -- Thornclaw Gatherer
UPDATE `creature` SET `position_x`=4263.0, `position_y`=-5455.1, `position_z`=74.22 WHERE `guid`=12195020 AND `map`=2825; -- Thornclaw Gatherer
UPDATE `creature` SET `position_x`=4260.9, `position_y`=-5461.0, `position_z`=73.36 WHERE `guid`=12195021 AND `map`=2825; -- Thornclaw Gatherer
UPDATE `creature` SET `position_x`=4252.1, `position_y`=-5645.4, `position_z`=72.56 WHERE `guid`=12195023 AND `map`=2825; -- Curious Yearling
UPDATE `creature` SET `position_x`=4251.2, `position_y`=-5492.5, `position_z`=68.60 WHERE `guid`=12195028 AND `map`=2825; -- Keen-Eyed Striker
UPDATE `creature` SET `position_x`=4280.4, `position_y`=-5618.0, `position_z`=73.00 WHERE `guid`=12195034 AND `map`=2825; -- Curious Yearling
UPDATE `creature` SET `position_x`=4273.2, `position_y`=-5615.5, `position_z`=73.19 WHERE `guid`=12195035 AND `map`=2825; -- Curious Yearling
UPDATE `creature` SET `position_x`=4310.3, `position_y`=-5602.9, `position_z`=73.20 WHERE `guid`=12195043 AND `map`=2825; -- Curious Yearling
UPDATE `creature` SET `position_x`=4335.9, `position_y`=-5636.5, `position_z`=73.44 WHERE `guid`=12195047 AND `map`=2825; -- Frostfang
UPDATE `creature` SET `position_x`=4336.8, `position_y`=-5641.3, `position_z`=73.53 WHERE `guid`=12195048 AND `map`=2825; -- Frostfang
UPDATE `creature` SET `position_x`=4337.8, `position_y`=-5638.6, `position_z`=73.63 WHERE `guid`=12195049 AND `map`=2825; -- Frostfang
UPDATE `creature` SET `position_x`=4478.2, `position_y`=-5497.8, `position_z`=97.16 WHERE `guid`=12195065 AND `map`=2825; -- Avatar of Determination
UPDATE `creature` SET `position_x`=4509.5, `position_y`=-5476.5, `position_z`=99.78 WHERE `guid`=12195066 AND `map`=2825; -- Terra Rumbler
UPDATE `creature` SET `position_x`=4512.5, `position_y`=-5488.5, `position_z`=102.11 WHERE `guid`=12195067 AND `map`=2825; -- Glacial Revenant
UPDATE `creature` SET `position_x`=4453.5, `position_y`=-5487.0, `position_z`=97.31 WHERE `guid`=12195069 AND `map`=2825; -- Glacial Revenant
UPDATE `creature` SET `position_x`=4457.5, `position_y`=-5487.0, `position_z`=97.02 WHERE `guid`=12195070 AND `map`=2825; -- Glacial Revenant
UPDATE `creature` SET `position_x`=4517.8, `position_y`=-5406.8, `position_z`=83.56 WHERE `guid`=12195074 AND `map`=2825; -- Terra Rumbler
UPDATE `creature` SET `position_x`=4513.6, `position_y`=-5340.6, `position_z`=79.78 WHERE `guid`=12195084 AND `map`=2825; -- Terra Rumbler
UPDATE `creature` SET `position_x`=4262.4, `position_y`=-5437.4, `position_z`=76.92 WHERE `guid`=12195089 AND `map`=2825; -- Thornclaw Gatherer
UPDATE `creature` SET `position_x`=4260.6, `position_y`=-5431.4, `position_z`=78.23 WHERE `guid`=12195090 AND `map`=2825; -- Thornclaw Gatherer
UPDATE `creature` SET `position_x`=4504.2, `position_y`=-5540.9, `position_z`=100.40 WHERE `guid`=12195092 AND `map`=2825; -- Frigid Mauler

-- Patrols: the Glacial Revenant pair 12195069/12195070 walks side by side between the bridge and the slope, the Avatar of Determination 12195065
-- between the bridge and the western ledge. Both walk back the way they came (path flag 1).
DELETE FROM `waypoint_path` WHERE `PathId` IN (24186900,24187600);
INSERT INTO `waypoint_path` (`PathId`,`MoveType`,`Flags`,`Velocity`,`Comment`) VALUES
(24186900,0,1,NULL,'Avatar of Determination - Patrol'),
(24187600,0,1,NULL,'Glacial Revenant - Patrol');
DELETE FROM `waypoint_path_node` WHERE `PathId` IN (24186900,24187600);
INSERT INTO `waypoint_path_node` (`PathId`,`NodeId`,`PositionX`,`PositionY`,`PositionZ`,`Orientation`,`Delay`) VALUES
(24186900,1,4474,-5449,99.73,NULL,0),
(24186900,2,4480,-5470,97.36,NULL,0),
(24186900,3,4482.5,-5488,97.62,NULL,0),
(24186900,4,4478.2,-5497.8,97.16,NULL,0),
(24186900,5,4474,-5508,97.83,NULL,0),
(24186900,6,4460,-5512.5,98.18,NULL,0),
(24187600,1,4453.5,-5487,97.31,NULL,10000),
(24187600,2,4459.2,-5476,96.43,NULL,0),
(24187600,3,4461.8,-5468.4,96.21,NULL,0),
(24187600,4,4466.5,-5460,96.72,NULL,0),
(24187600,5,4469.5,-5452,99.04,NULL,0),
(24187600,6,4472.6,-5436,99.70,NULL,0),
(24187600,7,4474.3,-5427.8,96.26,NULL,0),
(24187600,8,4475.5,-5419,92.52,NULL,5000);
DELETE FROM `creature_addon` WHERE `guid` IN (12195065,12195069);
INSERT INTO `creature_addon` (`guid`,`PathId`) VALUES (12195065,24186900),(12195069,24187600);
UPDATE `creature` SET `MovementType`=2, `wander_distance`=0 WHERE `guid` IN (12195065,12195069) AND `map`=2825;
-- The follower keeps to the leader's east side both ways: its angle flips at the path's end nodes 1 and 8.
UPDATE `creature_formations` SET `dist`=4, `angle`=270, `groupAI`=515, `point_1`=1, `point_2`=8 WHERE `leaderGUID`=12195069 AND `memberGUID`=12195070;
UPDATE `creature_formations` SET `groupAI`=515 WHERE `leaderGUID`=12195069 AND `memberGUID`=12195069;

-- Ruthless Totemcaller: it swings both weapons (off hand half the main hand), so its DamageModifier is the main hand's.
UPDATE `creature_template` SET `flags_extra`=`flags_extra`|0x800 WHERE `entry`=245143;
UPDATE `creature_template_difficulty` SET `DamageModifier`=2.74 WHERE `Entry`=245143 AND `DifficultyID` IN (8,23);
-- Normal and Heroic (the DifficultyID 0 row) get both weapons too, with no logged swing to size them with: the melee damage per
-- second stays that of one weapon at DamageModifier 1, so 1 / 1.5 with the off hand's half.
UPDATE `creature_template_difficulty` SET `DamageModifier`=0.6667 WHERE `Entry`=245143 AND `DifficultyID`=0;

-- Grizzled Warbringer's rider 245148: no auto attack of its own (StaticFlags4 0x200), the vehicle orders its Melee 1311572 (6 yd,
-- 100% weapon damage) at the vehicle's victim every 2 s.
DELETE FROM `creature_template_difficulty` WHERE `Entry`=245148 AND `DifficultyID` IN (8,23);
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`) SELECT `Entry`,8,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,0,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,2.4,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild` FROM `creature_template_difficulty` WHERE `Entry`=245148 AND `DifficultyID`=0;
INSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,`DamageModifier`,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild`) SELECT `Entry`,23,`LevelScalingDeltaMin`,`LevelScalingDeltaMax`,0,`HealthScalingExpansion`,`HealthModifier`,`ManaModifier`,`ArmorModifier`,2.4,`CreatureDifficultyID`,`TypeFlags`,`TypeFlags2`,`TypeFlags3`,`LootID`,`PickPocketLootID`,`SkinLootID`,`GoldMin`,`GoldMax`,`StaticFlags1`,`StaticFlags2`,`StaticFlags3`,`StaticFlags4`,`StaticFlags5`,`StaticFlags6`,`StaticFlags7`,`StaticFlags8`,`VerifiedBuild` FROM `creature_template_difficulty` WHERE `Entry`=245148 AND `DifficultyID`=0;
UPDATE `creature_template_difficulty` SET `StaticFlags4`=`StaticFlags4`|0x200 WHERE `Entry`=245148;
DELETE FROM `smart_scripts` WHERE `entryorguid`=245146 AND `source_type`=0 AND `id`=2;
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`target_type`,`comment`) VALUES
(245146,0,2,0,0,0,100,0,2000,2000,2000,2000,86,1311572,0,29,2,'Grizzled Warbringer - In Combat - Rider Casts \'Melee\' on Victim');

-- Cast timers: first cast and repeat after the engage, the 10th to 90th percentile of the retail casts.
UPDATE `smart_scripts` SET `event_param1`=11900, `event_param2`=16200, `event_param3`=28300, `event_param4`=30500 WHERE `entryorguid`=241869 AND `source_type`=0 AND `id`=0; -- Pulverize
UPDATE `smart_scripts` SET `event_param1`=5800, `event_param2`=10600, `event_param3`=17000, `event_param4`=24200 WHERE `entryorguid`=241869 AND `source_type`=0 AND `id`=1; -- Glacial Tomb
UPDATE `smart_scripts` SET `event_param1`=5800, `event_param2`=9700, `event_param3`=24300, `event_param4`=27900 WHERE `entryorguid`=241872 AND `source_type`=0 AND `id`=0; -- Frigid Roar
UPDATE `smart_scripts` SET `event_param1`=3800, `event_param2`=10600, `event_param3`=19400, `event_param4`=21800 WHERE `entryorguid`=241876 AND `source_type`=0 AND `id`=0; -- Cryo Surge
UPDATE `smart_scripts` SET `event_param1`=4900, `event_param2`=9600, `event_param3`=18200, `event_param4`=20600 WHERE `entryorguid`=241911 AND `source_type`=0 AND `id`=0; -- Rumbling Ward
UPDATE `smart_scripts` SET `event_param1`=0, `event_param2`=900, `event_param3`=2800, `event_param4`=4000 WHERE `entryorguid`=245139 AND `source_type`=0 AND `id`=0; -- Lightning Bolt
UPDATE `smart_scripts` SET `event_param1`=6300, `event_param2`=20500, `event_param3`=25500, `event_param4`=28000 WHERE `entryorguid`=245139 AND `source_type`=0 AND `id`=1; -- Arc Lightning
UPDATE `smart_scripts` SET `event_param1`=4600, `event_param2`=9200, `event_param3`=15800, `event_param4`=16200 WHERE `entryorguid`=245143 AND `source_type`=0 AND `id`=0; -- Magma Totem
UPDATE `smart_scripts` SET `event_param1`=0, `event_param2`=0, `event_param3`=2400, `event_param4`=2800 WHERE `entryorguid`=245145 AND `source_type`=0 AND `id`=0; -- Shoot
UPDATE `smart_scripts` SET `event_param1`=6400, `event_param2`=9500, `event_param3`=25200, `event_param4`=27900 WHERE `entryorguid`=245145 AND `source_type`=0 AND `id`=1; -- Bestial Wrath
UPDATE `smart_scripts` SET `event_param1`=13000, `event_param2`=40000, `event_param3`=23000, `event_param4`=29000 WHERE `entryorguid`=245145 AND `source_type`=0 AND `id`=2; -- Reposition
UPDATE `smart_scripts` SET `event_param1`=4000, `event_param2`=10500, `event_param3`=23000, `event_param4`=23500 WHERE `entryorguid`=245146 AND `source_type`=0 AND `id`=0; -- Primal Echo
UPDATE `smart_scripts` SET `event_param1`=9400, `event_param2`=16800, `event_param3`=18200, `event_param4`=23500 WHERE `entryorguid`=245146 AND `source_type`=0 AND `id`=1; -- Poison Spear Volley
UPDATE `smart_scripts` SET `event_param1`=0, `event_param2`=1400, `event_param3`=2500, `event_param4`=4700 WHERE `entryorguid`=241814 AND `source_type`=0 AND `id`=0; -- Earth Bolt
UPDATE `smart_scripts` SET `event_param1`=8100, `event_param2`=18600, `event_param3`=26700, `event_param4`=32800 WHERE `entryorguid`=241814 AND `source_type`=0 AND `id`=1; -- Healing Breeze
UPDATE `smart_scripts` SET `event_param1`=4200, `event_param2`=12400, `event_param3`=20600, `event_param4`=23100 WHERE `entryorguid`=241816 AND `source_type`=0 AND `id`=0; -- Razor Dive
-- Arc Lightning picks a random player (15 of its 16 completed retail casts hit another player than the tank).
UPDATE `smart_scripts` SET `target_type`=5, `target_param1`=0, `target_param2`=1 WHERE `entryorguid`=245139 AND `source_type`=0 AND `id`=1;
