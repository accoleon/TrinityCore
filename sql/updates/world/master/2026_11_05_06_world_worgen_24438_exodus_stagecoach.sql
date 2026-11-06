-- Item 942: 24438 Exodus, the Stagecoach ride from Greymane Manor to Prince Liam (map 654, phase 186).
-- Source: LoA-Pandaria-Playerbots v1.0.4 world.sql (MoP 5.4.8): creature_template VehicleId and ScriptName,
-- vehicle_template_accessory 43336/44928, script_waypoint 43336 (33 nodes) -> waypoint_path 4333600.
-- The 12.x spellclick stays: 72767 on 44928 = SpellEffect 73081 SUMMON 43336 (SummonProperties 3105, ride 72764)
-- + 763295 KILL_CREDIT 44928. 43336 had VehicleId 0, so the summoned harness could seat nobody.

-- Stagecoach Harness (VehicleId 958: horse, horse, caravan) and the caravan's harness model (959, as 44928).
UPDATE `creature_template` SET `VehicleId`=958, `ScriptName`='npc_stagecoach_harness' WHERE `entry`=43336;
UPDATE `creature_template` SET `VehicleId`=959 WHERE `entry`=43337;
UPDATE `creature_template` SET `ScriptName`='npc_stagecoach_carriage_exodus' WHERE `entry`=44928;

-- ObjectMgr::LoadVehicleTemplateAccessories skips the accessories of a vehicle that has no npc_spellclick_spells row, so
-- the harness needs one to carry its horses and caravan: 43336 -> 46598 (Ride Vehicle Hardcoded), as in LoA's world.sql.
-- Unit::HandleSpellClick honours no npc flag, so a player (the summoner or anyone else) could otherwise board the harness
-- itself; the condition keeps 46598 on 43336 for creatures (the accessories) only.
DELETE FROM `npc_spellclick_spells` WHERE `npc_entry`=43336;
INSERT INTO `npc_spellclick_spells` (`npc_entry`,`spell_id`,`cast_flags`,`user_type`) VALUES
(43336,46598,0,0);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup`=43336 AND `SourceEntry`=46598;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`ConditionStringValue1`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(18,43336,46598,0,0,52,0,64,0,0,'',1,0,0,'','Stagecoach Harness - Ride Vehicle Hardcoded - clicker is not a player');

-- 72764 (the ride spell of the harness summon, SummonProperties 3105) would seat the clicker on the harness, whose owner
-- leaving it despawns it; npc_stagecoach_harness seats the rider in the caravan instead.
DELETE FROM `spell_script_names` WHERE `spell_id`=72764 AND `ScriptName`='spell_gilneas_stagecoach_ride';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(72764,'spell_gilneas_stagecoach_ride');

-- Harness: two horses and the carriage. Carriage: Marie Allen, Gwen Armstead, Krennan Aranas, two Duskhaven
-- Watchmen and Lorna Crowley; seat 1 is the rider's.
DELETE FROM `vehicle_template_accessory` WHERE `entry` IN (43336,44928);
INSERT INTO `vehicle_template_accessory` (`entry`,`accessory_entry`,`seat_id`,`minion`,`description`,`summontype`,`summontimer`,`RideSpellID`) VALUES
(43336,43338,0,1,'Stagecoach Harness - Stagecoach Horse',8,0,NULL),
(43336,43338,1,1,'Stagecoach Harness - Stagecoach Horse',8,0,NULL),
(43336,44928,2,1,'Stagecoach Harness - Stagecoach Carriage',8,0,NULL),
(44928,38853,0,1,'Stagecoach Carriage - Marie Allen',8,0,NULL),
(44928,44460,2,1,'Stagecoach Carriage - Gwen Armstead',8,0,NULL),
(44928,36138,3,1,'Stagecoach Carriage - Krennan Aranas',8,0,NULL),
(44928,43907,4,1,'Stagecoach Carriage - Duskhaven Watchman',8,0,NULL),
(44928,43907,5,1,'Stagecoach Carriage - Duskhaven Watchman',8,0,NULL),
(44928,51409,6,1,'Stagecoach Carriage - Lorna Crowley',8,0,NULL);

-- The harness's road: manor gate (First Gate 196401) -> King's Gate 196412 (node 16) -> Prince Liam (node 30).
DELETE FROM `waypoint_path` WHERE `PathId`=4333600;
INSERT INTO `waypoint_path` (`PathId`,`MoveType`,`Flags`,`Velocity`,`Comment`) VALUES
(4333600,1,0,NULL,'Stagecoach Harness 43336 - 24438 Exodus');
DELETE FROM `waypoint_path_node` WHERE `PathId`=4333600;
INSERT INTO `waypoint_path_node` (`PathId`,`NodeId`,`PositionX`,`PositionY`,`PositionZ`,`Orientation`,`Delay`) VALUES
(4333600,1,-1681.45,2508.27,97.84,NULL,0),
(4333600,2,-1695.46,2486.82,92.64,NULL,0),
(4333600,3,-1704.99,2468.26,84.84,NULL,0),
(4333600,4,-1698.38,2447.65,80.77,NULL,0),
(4333600,5,-1698.42,2432.73,76.52,NULL,0),
(4333600,6,-1725.88,2390.50,60.80,NULL,0),
(4333600,7,-1735.64,2362.27,63.15,NULL,0),
(4333600,8,-1745.18,2343.69,67.34,NULL,0),
(4333600,9,-1746.53,2329.92,69.60,NULL,0),
(4333600,10,-1757.21,2300.38,75.77,NULL,0),
(4333600,11,-1776.38,2271.80,82.11,NULL,0),
(4333600,12,-1799.38,2251.48,87.64,NULL,0),
(4333600,13,-1826.19,2238.05,89.31,NULL,0),
(4333600,14,-1868.50,2174.60,89.31,NULL,0),
(4333600,15,-1872.45,2135.71,89.31,NULL,0),
(4333600,16,-1872.96,2075.18,89.31,NULL,0),
(4333600,17,-1881.14,2046.58,89.31,NULL,0),
(4333600,18,-1885.72,2019.56,89.31,NULL,0),
(4333600,19,-1876.85,1970.16,89.17,NULL,0),
(4333600,20,-1878.35,1921.33,89.13,NULL,0),
(4333600,21,-1890.52,1904.26,89.15,NULL,0),
(4333600,22,-1990.23,1901.42,89.28,NULL,0),
(4333600,23,-2036.81,1914.56,83.23,NULL,0),
(4333600,24,-2061.07,1905.41,73.95,NULL,0),
(4333600,25,-2093.23,1881.99,53.77,NULL,0),
(4333600,26,-2103.06,1870.42,46.52,NULL,0),
(4333600,27,-2122.61,1831.95,29.18,NULL,0),
(4333600,28,-2146.32,1814.97,19.03,NULL,0),
(4333600,29,-2186.33,1808.11,12.11,NULL,0),
(4333600,30,-2217.77,1809.60,11.78,NULL,0),
(4333600,31,-2239.38,1805.10,11.94,NULL,0),
(4333600,32,-2310.30,1774.33,11.05,NULL,0),
(4333600,33,-2376.50,1704.52,11.15,NULL,0);
