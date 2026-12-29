-- Strider Stampede (91347), Tranquil Repose: "Saddle me up!" seats the player on a Saddled Hawkstrider, and the bird that runs
-- over untilled earth, grubs and seed bags fills the bar (2, 5 and 10 percent each). Back at Ranger Valsarin the ride is credited.
-- Sources: quest_objectives (parts and weights); quest_poi_points (the garden's outline); the map conditions 143133, 142921 and
-- 147500 of the quest's points (the parts are shown with Saddled Up! 1245649, Valsarin without it until the bar is full); the
-- spells Mount Saddled Hawkstrider 1244807 (summons 247384), Saddled Up! 1245649 and its cancel 1245650; the Zygor step
-- ("Run over various objects and grubs", "Exit the Hawkstrider").
-- Estimates: the vehicle (349, the seat of the other hawkstriders a player rides; no source names this one's), its immunity (the
-- garden's hostile hawkstriders attack the bird, not the rider, and kill it under him), how many spawns
-- there are and where inside the outline (z from the navmesh), the 4 yards of the bird's reach, the 10 yards of Valsarin's, the
-- respawn times.

DELETE FROM `creature` WHERE `guid` BETWEEN 99866000 AND 99866043;
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99866000, 247391, 0, 7041.2, -4662.3, 109.3, 5.08, 45, 0, 0),
(99866001, 247391, 0, 7079.8, -4667.9, 102.46, 0.5, 45, 0, 0),
(99866002, 247391, 0, 7066.2, -4647.0, 105.26, 2.2, 45, 0, 0),
(99866003, 247391, 0, 7009.8, -4637.0, 112.39, 3.9, 45, 0, 0),
(99866004, 247391, 0, 7011.2, -4666.6, 112.05, 5.6, 45, 0, 0),
(99866005, 247391, 0, 7053.1, -4614.3, 106.98, 1.02, 45, 0, 0),
(99866006, 247391, 0, 7017.6, -4657.2, 112.54, 2.72, 45, 0, 0),
(99866007, 247391, 0, 7077.0, -4605.7, 102.94, 4.42, 45, 0, 0),
(99866008, 247391, 0, 7104.3, -4652.4, 98.27, 6.12, 45, 0, 0),
(99866009, 247391, 0, 7039.4, -4615.1, 109.25, 1.54, 45, 0, 0),
(99866010, 247391, 0, 7024.3, -4631.7, 110.41, 3.24, 45, 0, 0),
(99866011, 247391, 0, 7078.4, -4646.6, 103.4, 4.94, 45, 0, 0),
(99866012, 247391, 0, 7067.6, -4668.5, 104.69, 0.36, 45, 0, 0),
(99866013, 247391, 0, 7040.1, -4631.4, 109.01, 2.06, 45, 0, 0),
(99866014, 247391, 0, 7056.5, -4651.7, 107.01, 3.76, 45, 0, 0),
(99866015, 247391, 0, 7096.7, -4623.4, 98.23, 5.46, 45, 0, 0),
(99866016, 247391, 0, 7065.0, -4610.9, 105.59, 0.88, 45, 0, 0),
(99866017, 247391, 0, 7089.1, -4652.6, 101.66, 2.58, 45, 0, 0),
(99866018, 247391, 0, 7007.6, -4625.6, 112.0, 4.28, 45, 0, 0),
(99866019, 247391, 0, 7093.2, -4632.3, 98.96, 5.98, 45, 0, 0),
(99866020, 247391, 0, 7085.0, -4630.8, 100.38, 1.4, 45, 0, 0),
(99866021, 247391, 0, 7071.4, -4640.6, 103.92, 3.1, 45, 0, 0),
(99866022, 247391, 0, 7058.9, -4625.8, 105.1, 4.8, 45, 0, 0),
(99866023, 247391, 0, 7048.5, -4625.5, 107.22, 0.22, 45, 0, 0),
(99866024, 247391, 0, 7022.8, -4664.7, 111.69, 1.92, 45, 0, 0),
(99866025, 247391, 0, 7099.7, -4611.7, 99.46, 3.62, 45, 0, 0),
(99866026, 247389, 0, 7035.9, -4643.5, 109.69, 5.32, 45, 2, 1),
(99866027, 247389, 0, 7116.0, -4662.3, 96.63, 0.74, 45, 2, 1),
(99866028, 247389, 0, 7072.5, -4654.3, 104.41, 2.44, 45, 2, 1),
(99866029, 247389, 0, 7049.3, -4644.7, 107.97, 4.14, 45, 2, 1),
(99866030, 247389, 0, 7015.0, -4647.2, 112.93, 5.84, 45, 2, 1),
(99866031, 247389, 0, 7058.0, -4638.6, 105.96, 1.26, 45, 2, 1),
(99866032, 247389, 0, 7043.4, -4654.2, 108.92, 2.96, 45, 2, 1),
(99866033, 247389, 0, 7100.8, -4661.5, 99.03, 4.66, 45, 2, 1),
(99866034, 247389, 0, 7104.9, -4623.6, 97.35, 0.08, 45, 2, 1),
(99866035, 247389, 0, 7022.7, -4618.2, 111.33, 1.78, 45, 2, 1),
(99866036, 247389, 0, 7045.0, -4670.9, 108.64, 3.48, 45, 2, 1),
(99866037, 247389, 0, 7006.3, -4653.2, 112.51, 5.18, 45, 2, 1),
(99866038, 248102, 0, 7033.6, -4623.8, 109.95, 0.6, 45, 0, 0),
(99866039, 248102, 0, 7115.9, -4641.2, 95.07, 2.3, 45, 0, 0),
(99866040, 248102, 0, 7029.0, -4656.9, 111.3, 4.0, 45, 0, 0),
(99866041, 248102, 0, 7102.2, -4639.0, 97.77, 5.7, 45, 0, 0),
(99866042, 248102, 0, 7080.1, -4616.2, 101.68, 1.12, 45, 0, 0),
(99866043, 248102, 0, 7050.4, -4605.8, 108.63, 2.82, 45, 0, 0);

UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (247384, 247389, 247391, 248102);
UPDATE `creature_template` SET `VehicleId`=349, `unit_flags`=768 WHERE `entry`=247384; -- 768 = immune to players and to creatures

DELETE FROM `gossip_menu` WHERE `MenuID`=10248307;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES
(10248307, 16777215, 0);

DELETE FROM `creature_template_gossip` WHERE `CreatureID`=248307;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`, `VerifiedBuild`) VALUES
(248307, 10248307, 0);

DELETE FROM `gossip_menu_option` WHERE `MenuID`=10248307;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionNpc`, `OptionText`, `Flags`) VALUES
(10248307, 134809, 0, 0, 'Saddle me up!', 1);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (247384, 247389, 247391, 248102, 248307);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(248307, 0, 0, 1, 62, 0, 10248307, 0, 0, 0, 0, 72, 0, 0, 7, 'Ranger Valsarin - On gossip option 0 - Close gossip'),
(248307, 0, 1, 2, 61, 0, 0, 0, 0, 0, 0, 33, 248080, 0, 7, 'Ranger Valsarin - On link - Credit the talk of Strider Stampede'),
(248307, 0, 2, 0, 61, 0, 0, 0, 0, 0, 0, 134, 1244807, 2, 7, 'Ranger Valsarin - On link - Player casts Mount Saddled Hawkstrider'),
(248307, 0, 3, 0, 10, 0, 1, 10, 1000, 1000, 1, 33, 248307, 0, 7, 'Ranger Valsarin - A player on Strider Stampede within 10 yards - Credit the return (counts once the bar is full)'),
(247384, 0, 0, 1, 54, 0, 0, 0, 0, 0, 0, 8, 0, 0, 1, 'Saddled Hawkstrider - Just summoned - Set passive'),
(247384, 0, 1, 0, 61, 0, 0, 0, 0, 0, 0, 134, 46598, 2, 1, 'Saddled Hawkstrider - On link - Summoner casts Ride Vehicle Hardcoded'),
(247384, 0, 2, 0, 27, 512, 0, 0, 0, 0, 0, 134, 1245649, 2, 7, 'Saddled Hawkstrider - Passenger boarded (while charmed) - Rider casts Saddled Up!'),
(247384, 0, 3, 4, 28, 512, 0, 0, 0, 0, 0, 134, 1245650, 2, 7, 'Saddled Hawkstrider - Passenger removed (while charmed) - Rider casts Cancel Saddled Up'),
(247384, 0, 4, 0, 61, 512, 0, 0, 0, 0, 0, 41, 1000, 0, 1, 'Saddled Hawkstrider - On link - Despawn'),
(247391, 0, 0, 1, 10, 1, 1, 4, 0, 0, 1, 33, 247391, 0, 7, 'Untilled Earth - A player riding the Saddled Hawkstrider within 4 yards - Credit the player, once per spawn'),
(247391, 0, 1, 0, 61, 0, 0, 0, 0, 0, 0, 41, 500, 45, 1, 'Untilled Earth - On link - Despawn and respawn'),
(247389, 0, 0, 1, 10, 1, 1, 4, 0, 0, 1, 33, 247389, 0, 7, 'Mulch Muncher - A player riding the Saddled Hawkstrider within 4 yards - Credit the player, once per spawn'),
(247389, 0, 1, 0, 61, 0, 0, 0, 0, 0, 0, 37, 0, 0, 1, 'Mulch Muncher - On link - Die'),
(248102, 0, 0, 1, 10, 1, 1, 4, 0, 0, 1, 33, 248102, 0, 7, 'Bag of Seeds - A player riding the Saddled Hawkstrider within 4 yards - Credit the player, once per spawn'),
(248102, 0, 1, 0, 61, 0, 0, 0, 0, 0, 0, 41, 500, 45, 1, 'Bag of Seeds - On link - Despawn and respawn');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=10248307 AND `SourceEntry`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceEntry` IN (247389, 247391, 248102, 248307) AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(15, 10248307, 0, 0, 0, 47, 0, 91347, 8, 0, 0, 'Ranger Valsarin - Saddle me up! while Strider Stampede is incomplete'),
(15, 10248307, 0, 0, 0, 56, 0, 147500, 0, 0, 0, 'Ranger Valsarin - Saddle me up! to a player not riding whose bar is not full'),
(22, 4, 248307, 0, 0, 47, 0, 91347, 8, 0, 0, 'Ranger Valsarin - return credit only for a player with Strider Stampede incomplete'),
(22, 1, 247391, 0, 0, 47, 0, 91347, 8, 0, 0, 'Untilled Earth - only for a player with Strider Stampede incomplete'),
(22, 1, 247391, 0, 0, 1, 0, 1245649, 0, 0, 0, 'Untilled Earth - only for a player with Saddled Up!'),
(22, 1, 247389, 0, 0, 47, 0, 91347, 8, 0, 0, 'Mulch Muncher - only for a player with Strider Stampede incomplete'),
(22, 1, 247389, 0, 0, 1, 0, 1245649, 0, 0, 0, 'Mulch Muncher - only for a player with Saddled Up!'),
(22, 1, 248102, 0, 0, 47, 0, 91347, 8, 0, 0, 'Bag of Seeds - only for a player with Strider Stampede incomplete'),
(22, 1, 248102, 0, 0, 1, 0, 1245649, 0, 0, 0, 'Bag of Seeds - only for a player with Saddled Up!');
