-- Isle of Dorn and Dornogal quests whose objectives count a credit creature: Secure the Beach (78533), To Dornogal (78534), They Come from
-- Below (78535), The Archive (78468), How Scandalous! (80207), Withheld Information (79522), Something Hidden (79523), Report to the
-- Councilward (79525), Weapons and Warriors (78996), Prairie Fever (78469).
-- Places: the guides' points and quest_poi_points; heights from the `.bots floors` surfaces and the navmesh.
-- 78535: the flight on Lokren has no vehicle data on this server. The click carries the player down into Dornogal, where the invaders the
-- progress bar counts are fought on foot; only a player on the quest sees them.
-- 78468: the Prismatic Codex is a button of the client this server has no data for; the memory is seen on coming to the Repository.
-- Estimates: the invaders' number, places, health and damage and which of them is the extra small one; Zirix's health and damage;
-- which hidden credit belongs to which warrior, crate and jar; the reach of the come-near credits; every respawn time.

UPDATE `creature_template` SET `AIName`='SmartAI', `unit_flags`=`unit_flags`|33554432 WHERE `entry` IN (216643, 219753, 219868, 219941, 222003, 222335);
UPDATE `creature_template` SET `npcflag`=1, `AIName`='SmartAI' WHERE `entry` IN (214459, 214460, 214461, 214462, 214463, 219395);
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=216094;
UPDATE `creature_template` SET `ScriptName`='npc_dornogal_talk_credit' WHERE `entry`=219399;
UPDATE `creature_template` SET `KillCredit1`=219573, `faction`=16, `AIName`='SmartAI', `ScriptName`='' WHERE `entry`=211858;
UPDATE `creature_template` SET `KillCredit1`=216604, `faction`=16, `AIName`='SmartAI' WHERE `entry`=212935;
UPDATE `creature_template` SET `KillCredit1`=216603, `faction`=16, `AIName`='SmartAI' WHERE `entry`=214933;
UPDATE `creature_template` SET `KillCredit1`=218092, `faction`=16, `AIName`='SmartAI' WHERE `entry`=214934;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=2677, `HealthModifier`=10, `DamageModifier`=0.3 WHERE `Entry`=211858;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=2677, `HealthModifier`=1, `DamageModifier`=0.1 WHERE `Entry`=212935;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=2677, `HealthModifier`=0.5, `DamageModifier`=0.1 WHERE `Entry`=214933;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=2677, `HealthModifier`=0.3, `DamageModifier`=0.1 WHERE `Entry`=214934;
UPDATE `gameobject_template` SET `AIName`='SmartGameObjectAI' WHERE `entry` IN (433090, 433101, 433102, 433109, 433929);

DELETE FROM `creature` WHERE `guid` BETWEEN 99990300 AND 99990339;
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`, `PhaseId`) VALUES
(99990300, 216643, 2552, 1946.3, -927.7, 23.4, 3.1, 60, 0, 0, 22642),
(99990301, 222003, 2552, 2247.2, -2238.3, 253.2, 3.9, 60, 0, 0, 0),
(99990302, 219753, 2552, 2400.8, -2293.5, 163, 3.4, 60, 0, 0, 0),
(99990303, 222335, 2552, 2463.7, -2147.3, 188.3, 0.8, 60, 0, 0, 0),
(99990304, 219868, 2552, 2610, -2581, 182.7, 0, 60, 0, 0, 0),
(99990305, 219941, 2552, 3214.9, -2701.3, 402.8, 0, 60, 0, 0, 0),
(99990306, 219395, 2552, 2623.4, -2584.6, 183.2, 2.9, 15, 0, 0, 0),
(99990307, 219395, 2552, 2627.6, -2578.7, 183.2, 3.3, 15, 0, 0, 0),
(99990308, 219395, 2552, 2624.5, -2574.7, 183.2, 3.6, 15, 0, 0, 0),
(99990309, 219395, 2552, 2607.1, -2562.4, 182.1, 4.9, 15, 0, 0, 0),
(99990310, 219395, 2552, 2605.2, -2559.4, 182.0, 5.0, 15, 0, 0, 0),
(99990311, 214459, 2552, 927.5, -1875.5, 89.92, 4.0, 60, 0, 0, 0),
(99990312, 214460, 2552, 1023.2, -1940.4, 79.62, 2.5, 60, 0, 0, 0),
(99990313, 214461, 2552, 625.5, -2137.2, 239.78, 1.0, 60, 0, 0, 0),
(99990314, 214462, 2552, 625.5, -2133.8, 239.78, 5.3, 60, 0, 0, 0),
(99990315, 214463, 2552, 624.9, -2159.2, 300.77, 1.6, 60, 0, 0, 0),
(99990316, 212935, 2552, 2380, -2322, 163.1, 0.9, 60, 3, 1, 0),
(99990317, 214933, 2552, 2360, -2342, 162.7, 2.1, 60, 3, 1, 0),
(99990318, 212935, 2552, 2380, -2362, 162.8, 3.4, 60, 3, 1, 0),
(99990319, 214934, 2552, 2400, -2358, 163.3, 4.6, 60, 3, 1, 0),
(99990320, 212935, 2552, 2420, -2380, 162.8, 5.8, 60, 3, 1, 0),
(99990321, 214933, 2552, 2440, -2362, 163.0, 0.4, 60, 3, 1, 0),
(99990322, 212935, 2552, 2460, -2380, 162.9, 1.7, 60, 3, 1, 0),
(99990323, 214934, 2552, 2480, -2362, 163.0, 2.9, 60, 3, 1, 0),
(99990324, 212935, 2552, 2500, -2380, 162.9, 4.1, 60, 3, 1, 0),
(99990325, 214933, 2552, 2360, -2260, 162.7, 5.3, 60, 3, 1, 0),
(99990326, 212935, 2552, 2380, -2242, 162.7, 0.2, 60, 3, 1, 0),
(99990327, 214933, 2552, 2400, -2262, 163.0, 1.4, 60, 3, 1, 0),
(99990328, 212935, 2552, 2420, -2240, 163.0, 2.6, 60, 3, 1, 0),
(99990329, 214934, 2552, 2440, -2220, 163.0, 3.8, 60, 3, 1, 0),
(99990330, 212935, 2552, 2480, -2240, 163.6, 5.0, 60, 3, 1, 0),
(99990331, 214933, 2552, 2520, -2240, 162.9, 6.1, 60, 3, 1, 0),
(99990332, 212935, 2552, 2540, -2280, 163.9, 1.0, 60, 3, 1, 0),
(99990333, 214933, 2552, 2520, -2300, 163.2, 2.2, 60, 3, 1, 0),
(99990334, 212935, 2552, 2520, -2342, 163.0, 3.5, 60, 3, 1, 0);

DELETE FROM `gameobject` WHERE `guid` BETWEEN 99938300 AND 99938302;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99938300, 416400, 2552, 978.2, -1844.7, 92.5, 0, 0, 1, 60, 255, 1),
(99938301, 416411, 2552, 899, -1893.4, 90.5, 0, 0, 1, 60, 255, 1),
(99938302, 414869, 2552, 649.4, -2092.5, 240.23, 0, 0, 1, 60, 255, 1);

DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (214459, 214460, 214461, 214462, 214463);
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(214459, 10214459),
(214460, 10214460),
(214461, 10214461),
(214462, 10214462),
(214463, 10214463);
DELETE FROM `gossip_menu` WHERE `MenuID` IN (34393, 10214459, 10214460, 10214461, 10214462, 10214463);
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES
(34393, 16777215, 0),
(10214459, 16777215, 0),
(10214460, 16777215, 0),
(10214461, 16777215, 0),
(10214462, 16777215, 0),
(10214463, 16777215, 0);
DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (34008, 34393, 10214459, 10214460, 10214461, 10214462, 10214463);
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`, `Flags`, `ActionMenuID`) VALUES
(34008, 121126, 0, '<Hand over the pottery.>', 1, 0),
(34393, 121544, 0, '<Pick up the jar.>', 1, 0),
(10214459, 120276, 0, '<Explain the farmers'' situation and their offer of pearls as a reward.>', 1, 0),
(10214460, 120275, 0, '<Explain the farmers'' situation and their offer of pearls as a reward.>', 1, 0),
(10214461, 120274, 0, '<Explain the farmers'' situation and their offer of pearls as a reward.>', 1, 0),
(10214462, 120267, 0, '<Explain the farmers'' situation and their offer of pearls as a reward.>', 1, 0),
(10214463, 120277, 0, '<Explain the farmers'' situation and their offer of pearls as a reward.>', 1, 0);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (211858, 212696, 212935, 214459, 214460, 214461, 214462, 214463, 214933, 214934, 216094, 216643, 219395, 219753, 219868, 219941, 222003, 222335);
DELETE FROM `smart_scripts` WHERE `source_type`=1 AND `entryorguid` IN (433090, 433101, 433102, 433109, -99530606, -99530607, -99530608);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `target_type`, `target_param1`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(216643, 0, 0, 0, 10, 0, 2, 15, 0, 0, 1, 33, 216643, 0, 0, 7, 0, 0, 0, 0, 0, 'Regroup with Magni - OOC LOS player 15 yd - Quest Credit'),
(222003, 0, 0, 0, 10, 0, 2, 20, 0, 0, 1, 33, 222003, 0, 0, 7, 0, 0, 0, 0, 0, 'Dornogal reached - OOC LOS player 20 yd - Quest Credit'),
(219753, 0, 0, 0, 10, 0, 2, 20, 0, 0, 1, 33, 219753, 0, 0, 7, 0, 0, 0, 0, 0, 'Regroup with Baelgrim - OOC LOS player 20 yd - Quest Credit'),
(222335, 0, 0, 0, 10, 0, 2, 5, 0, 0, 1, 33, 222335, 0, 0, 7, 0, 0, 0, 0, 0, 'Prismatic Codex - OOC LOS player 5 yd - Quest Credit'),
(219868, 0, 0, 0, 10, 0, 2, 20, 0, 0, 1, 33, 219868, 0, 0, 7, 0, 0, 0, 0, 0, 'Scene investigated - OOC LOS player 20 yd - Quest Credit'),
(219941, 0, 0, 0, 10, 0, 2, 12, 0, 0, 1, 33, 219941, 0, 0, 7, 0, 0, 0, 0, 0, 'Entered office - OOC LOS player 12 yd - Quest Credit'),
(211858, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 33, 222098, 0, 0, 18, 50, 0, 0, 0, 0, 'Queensguard Zirix - On aggro - Quest Credit'),
(211858, 0, 1, 2, 2, 1, 0, 85, 0, 0, 0, 33, 219573, 0, 0, 18, 50, 0, 0, 0, 0, 'Queensguard Zirix - Under 85% health - Quest Credit'),
(211858, 0, 2, 0, 61, 0, 0, 0, 0, 0, 0, 67, 1, 7000, 7000, 1, 0, 0, 0, 0, 0, 'Queensguard Zirix - Under 85% health - Her swarm comes for 7 s'),
(211858, 0, 3, 4, 59, 0, 1, 0, 0, 0, 0, 33, 219573, 0, 0, 18, 50, 0, 0, 0, 0, 'Queensguard Zirix - The swarm is over - Quest Credit'),
(211858, 0, 4, 5, 61, 0, 0, 0, 0, 0, 0, 33, 219575, 0, 0, 18, 50, 0, 0, 0, 0, 'Queensguard Zirix - The swarm is over - Quest Credit'),
(211858, 0, 5, 0, 61, 0, 0, 0, 0, 0, 0, 41, 0, 30, 0, 1, 0, 0, 0, 0, 0, 'Queensguard Zirix - The swarm is over - Withdraw'),
(211858, 0, 6, 7, 6, 0, 0, 0, 0, 0, 0, 33, 219573, 0, 0, 18, 50, 0, 0, 0, 0, 'Queensguard Zirix - On death - Quest Credit'),
(211858, 0, 7, 0, 61, 0, 0, 0, 0, 0, 0, 33, 219575, 0, 0, 18, 50, 0, 0, 0, 0, 'Queensguard Zirix - On death - Quest Credit'),
(211858, 0, 8, 0, 37, 0, 0, 0, 0, 0, 0, 116, 5, 0, 0, 1, 0, 0, 0, 0, 0, 'Queensguard Zirix - On AI init - Corpse Lasts 5 s'),
(212696, 0, 0, 1, 73, 0, 0, 0, 0, 0, 0, 33, 216616, 0, 0, 7, 0, 0, 0, 0, 0, 'Lokren - On spellclick - Quest Credit'),
(212696, 0, 1, 2, 61, 0, 0, 0, 0, 0, 0, 33, 219729, 0, 0, 7, 0, 0, 0, 0, 0, 'Lokren - On spellclick - Quest Credit'),
(212696, 0, 2, 0, 61, 0, 0, 0, 0, 0, 0, 62, 2552, 0, 0, 7, 0, 2396.5, -2295.5, 163, 4.7, 'Lokren - On spellclick - Carry The Player'),
(212935, 0, 0, 1, 37, 0, 0, 0, 0, 0, 0, 116, 5, 0, 0, 1, 0, 0, 0, 0, 0, 'Armored Subjugator - On AI init - Corpse Lasts 5 s'),
(212935, 0, 1, 0, 61, 0, 0, 0, 0, 0, 0, 8, 1, 0, 0, 1, 0, 0, 0, 0, 0, 'Armored Subjugator - On AI init - React Defensive'),
(214933, 0, 0, 1, 37, 0, 0, 0, 0, 0, 0, 116, 5, 0, 0, 1, 0, 0, 0, 0, 0, 'Invading Depthlurker - On AI init - Corpse Lasts 5 s'),
(214933, 0, 1, 0, 61, 0, 0, 0, 0, 0, 0, 8, 1, 0, 0, 1, 0, 0, 0, 0, 0, 'Invading Depthlurker - On AI init - React Defensive'),
(214934, 0, 0, 1, 37, 0, 0, 0, 0, 0, 0, 116, 5, 0, 0, 1, 0, 0, 0, 0, 0, 'Invading Depthlurker - On AI init - Corpse Lasts 5 s'),
(214934, 0, 1, 0, 61, 0, 0, 0, 0, 0, 0, 8, 1, 0, 0, 1, 0, 0, 0, 0, 0, 'Invading Depthlurker - On AI init - React Defensive'),
(219395, 0, 0, 1, 64, 0, 0, 0, 0, 0, 0, 72, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Line Worker - On gossip hello - Close Gossip'),
(219395, 0, 1, 2, 61, 0, 0, 0, 0, 0, 0, 33, 219891, 0, 0, 7, 0, 0, 0, 0, 0, 'Line Worker - On gossip hello - Quest Credit'),
(219395, 0, 2, 0, 61, 0, 0, 0, 0, 0, 0, 41, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Line Worker - On gossip hello - Despawn'),
(214459, 0, 0, 1, 62, 0, 10214459, 0, 0, 0, 0, 72, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Garrak - On option selected - Close Gossip'),
(214459, 0, 1, 2, 61, 0, 0, 0, 0, 0, 0, 33, 215228, 0, 0, 7, 0, 0, 0, 0, 0, 'Garrak - On option selected - Quest Credit'),
(214459, 0, 2, 0, 61, 0, 0, 0, 0, 0, 0, 33, 215286, 0, 0, 7, 0, 0, 0, 0, 0, 'Garrak - On option selected - Hidden Quest Credit'),
(214460, 0, 0, 1, 62, 0, 10214460, 0, 0, 0, 0, 72, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Kaldrinn - On option selected - Close Gossip'),
(214460, 0, 1, 2, 61, 0, 0, 0, 0, 0, 0, 33, 215228, 0, 0, 7, 0, 0, 0, 0, 0, 'Kaldrinn - On option selected - Quest Credit'),
(214460, 0, 2, 0, 61, 0, 0, 0, 0, 0, 0, 33, 215285, 0, 0, 7, 0, 0, 0, 0, 0, 'Kaldrinn - On option selected - Hidden Quest Credit'),
(214461, 0, 0, 1, 62, 0, 10214461, 0, 0, 0, 0, 72, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Eiggard - On option selected - Close Gossip'),
(214461, 0, 1, 2, 61, 0, 0, 0, 0, 0, 0, 33, 215228, 0, 0, 7, 0, 0, 0, 0, 0, 'Eiggard - On option selected - Quest Credit'),
(214461, 0, 2, 0, 61, 0, 0, 0, 0, 0, 0, 33, 215284, 0, 0, 7, 0, 0, 0, 0, 0, 'Eiggard - On option selected - Hidden Quest Credit'),
(214462, 0, 0, 1, 62, 0, 10214462, 0, 0, 0, 0, 72, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Bertola - On option selected - Close Gossip'),
(214462, 0, 1, 2, 61, 0, 0, 0, 0, 0, 0, 33, 215228, 0, 0, 7, 0, 0, 0, 0, 0, 'Bertola - On option selected - Quest Credit'),
(214462, 0, 2, 0, 61, 0, 0, 0, 0, 0, 0, 33, 215279, 0, 0, 7, 0, 0, 0, 0, 0, 'Bertola - On option selected - Hidden Quest Credit'),
(214463, 0, 0, 1, 62, 0, 10214463, 0, 0, 0, 0, 72, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Merrimack - On option selected - Close Gossip'),
(214463, 0, 1, 2, 61, 0, 0, 0, 0, 0, 0, 33, 215228, 0, 0, 7, 0, 0, 0, 0, 0, 'Merrimack - On option selected - Quest Credit'),
(214463, 0, 2, 0, 61, 0, 0, 0, 0, 0, 0, 33, 215287, 0, 0, 7, 0, 0, 0, 0, 0, 'Merrimack - On option selected - Hidden Quest Credit'),
(216094, 0, 0, 1, 62, 0, 34008, 0, 0, 0, 0, 72, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Kodun - On option selected - Close Gossip'),
(216094, 0, 1, 0, 61, 0, 0, 0, 0, 0, 0, 33, 219018, 0, 0, 7, 0, 0, 0, 0, 0, 'Kodun - On option selected - Quest Credit'),
(433090, 1, 0, 0, 70, 0, 2, 0, 0, 0, 0, 33, 219895, 0, 0, 7, 0, 0, 0, 0, 0, 'Infused Underclay - On opened - Quest Credit'),
(433101, 1, 0, 0, 70, 0, 2, 0, 0, 0, 0, 33, 219895, 0, 0, 7, 0, 0, 0, 0, 0, 'Bag of Glowing Shards - On opened - Quest Credit'),
(433102, 1, 0, 0, 70, 0, 2, 0, 0, 0, 0, 33, 219895, 0, 0, 7, 0, 0, 0, 0, 0, 'Bundle of Receipts - On opened - Quest Credit'),
(433109, 1, 0, 0, 70, 0, 2, 0, 0, 0, 0, 33, 219895, 0, 0, 7, 0, 0, 0, 0, 0, 'Nerubian Silk Ropes - On opened - Quest Credit'),
(-99530606, 1, 0, 1, 62, 0, 34393, 0, 0, 0, 0, 72, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Pottery Jar 1 - On option selected - Close Gossip'),
(-99530606, 1, 1, 2, 61, 0, 0, 0, 0, 0, 0, 33, 220303, 0, 0, 7, 0, 0, 0, 0, 0, 'Pottery Jar 1 - On option selected - Quest Credit'),
(-99530606, 1, 2, 3, 61, 0, 0, 0, 0, 0, 0, 33, 220386, 0, 0, 7, 0, 0, 0, 0, 0, 'Pottery Jar 1 - On option selected - Hidden Quest Credit'),
(-99530606, 1, 3, 0, 61, 0, 0, 0, 0, 0, 0, 41, 0, 15, 0, 1, 0, 0, 0, 0, 0, 'Pottery Jar 1 - On option selected - Despawn'),
(-99530607, 1, 0, 1, 62, 0, 34393, 0, 0, 0, 0, 72, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Pottery Jar 2 - On option selected - Close Gossip'),
(-99530607, 1, 1, 2, 61, 0, 0, 0, 0, 0, 0, 33, 220303, 0, 0, 7, 0, 0, 0, 0, 0, 'Pottery Jar 2 - On option selected - Quest Credit'),
(-99530607, 1, 2, 3, 61, 0, 0, 0, 0, 0, 0, 33, 220387, 0, 0, 7, 0, 0, 0, 0, 0, 'Pottery Jar 2 - On option selected - Hidden Quest Credit'),
(-99530607, 1, 3, 0, 61, 0, 0, 0, 0, 0, 0, 41, 0, 15, 0, 1, 0, 0, 0, 0, 0, 'Pottery Jar 2 - On option selected - Despawn'),
(-99530608, 1, 0, 1, 62, 0, 34393, 0, 0, 0, 0, 72, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Pottery Jar 3 - On option selected - Close Gossip'),
(-99530608, 1, 1, 2, 61, 0, 0, 0, 0, 0, 0, 33, 220303, 0, 0, 7, 0, 0, 0, 0, 0, 'Pottery Jar 3 - On option selected - Quest Credit'),
(-99530608, 1, 2, 3, 61, 0, 0, 0, 0, 0, 0, 33, 220388, 0, 0, 7, 0, 0, 0, 0, 0, 'Pottery Jar 3 - On option selected - Hidden Quest Credit'),
(-99530608, 1, 3, 0, 61, 0, 0, 0, 0, 0, 0, 41, 0, 15, 0, 1, 0, 0, 0, 0, 0, 'Pottery Jar 3 - On option selected - Despawn');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup` IN (34008, 34393, 10214459, 10214460, 10214461, 10214462, 10214463) AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceId`=0 AND `SourceEntry` IN (212696, 216643, 219395, 219753, 219868, 219941, 222003, 222335);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceId`=1 AND `SourceEntry` IN (-99530606, -99530607, -99530608);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=32 AND `SourceGroup`=5 AND `SourceEntry` IN (212935, 214933, 214934);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=32 AND `SourceGroup`=8 AND `SourceEntry` IN (414869, 416400, 416411);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `Comment`) VALUES
(22, 1, 216643, 0, 0, 9, 0, 78533, 0, 0, '', 0, 'Regroup with Magni - only while Secure the Beach is taken'),
(22, 1, 222003, 0, 0, 9, 0, 78534, 0, 0, '', 0, 'Dornogal reached - only while To Dornogal is taken'),
(22, 1, 219753, 0, 0, 9, 0, 78535, 0, 0, '', 0, 'Regroup with Baelgrim - only while They Come from Below is taken'),
(22, 1, 212696, 0, 0, 9, 0, 78535, 0, 0, '', 0, 'Lokren - only while They Come from Below is taken'),
(22, 1, 222335, 0, 0, 9, 0, 78468, 0, 0, '', 0, 'Prismatic Codex - only while The Archive is taken'),
(22, 1, 219868, 0, 0, 9, 0, 80207, 0, 0, '', 0, 'Scene investigated - only while How Scandalous! is taken'),
(22, 1, 219941, 0, 0, 9, 0, 79525, 0, 0, '', 0, 'Entered office - only while Report to the Councilward is taken'),
(22, 1, 219395, 0, 0, 9, 0, 79522, 0, 0, '', 0, 'Line Worker - only while Withheld Information is taken'),
(22, 1, -99530606, 1, 0, 48, 0, 448097, 0, 0, '', 0, 'Pottery Jar 1 - once per player'),
(22, 1, -99530607, 1, 0, 48, 0, 448098, 0, 0, '', 0, 'Pottery Jar 2 - once per player'),
(22, 1, -99530608, 1, 0, 48, 0, 448099, 0, 0, '', 0, 'Pottery Jar 3 - once per player'),
(15, 34393, 0, 0, 0, 9, 0, 78469, 0, 0, '', 0, 'Pottery Jar - only while Prairie Fever is taken'),
(15, 34008, 0, 0, 0, 9, 0, 78469, 0, 0, '', 0, 'Kodun - only while Prairie Fever is taken'),
(15, 34008, 0, 0, 0, 48, 0, 448096, 0, 3, '', 0, 'Kodun - once the three jars are picked up'),
(15, 10214459, 0, 0, 0, 9, 0, 78996, 0, 0, '', 0, 'Garrak - only while Weapons and Warriors is taken'),
(15, 10214459, 0, 0, 0, 48, 0, 445625, 0, 0, '', 0, 'Garrak - until he is recruited'),
(15, 10214460, 0, 0, 0, 9, 0, 78996, 0, 0, '', 0, 'Kaldrinn - only while Weapons and Warriors is taken'),
(15, 10214460, 0, 0, 0, 48, 0, 445624, 0, 0, '', 0, 'Kaldrinn - until recruited'),
(15, 10214461, 0, 0, 0, 9, 0, 78996, 0, 0, '', 0, 'Eiggard - only while Weapons and Warriors is taken'),
(15, 10214461, 0, 0, 0, 48, 0, 445623, 0, 0, '', 0, 'Eiggard - until recruited'),
(15, 10214462, 0, 0, 0, 9, 0, 78996, 0, 0, '', 0, 'Bertola - only while Weapons and Warriors is taken'),
(15, 10214462, 0, 0, 0, 48, 0, 445606, 0, 0, '', 0, 'Bertola - until recruited'),
(15, 10214463, 0, 0, 0, 9, 0, 78996, 0, 0, '', 0, 'Merrimack - only while Weapons and Warriors is taken'),
(15, 10214463, 0, 0, 0, 48, 0, 445626, 0, 0, '', 0, 'Merrimack - until recruited'),
(32, 5, 212935, 0, 0, 9, 0, 78535, 0, 0, '', 0, 'Armored Subjugator - seen while They Come from Below is taken'),
(32, 5, 214933, 0, 0, 9, 0, 78535, 0, 0, '', 0, 'Invading Depthlurker - seen while They Come from Below is taken'),
(32, 5, 214934, 0, 0, 9, 0, 78535, 0, 0, '', 0, 'Invading Depthlurker - seen while They Come from Below is taken'),
(32, 8, 416400, 0, 0, 9, 0, 78996, 0, 0, '', 0, 'Weapons Crate 1 - seen while Weapons and Warriors is taken'),
(32, 8, 416400, 0, 0, 48, 0, 445618, 0, 0, '', 0, 'Weapons Crate 1 - until it is taken'),
(32, 8, 416411, 0, 0, 9, 0, 78996, 0, 0, '', 0, 'Weapons Crate 2 - seen while Weapons and Warriors is taken'),
(32, 8, 416411, 0, 0, 48, 0, 445627, 0, 0, '', 0, 'Weapons Crate 2 - until it is taken'),
(32, 8, 414869, 0, 0, 9, 0, 78996, 0, 0, '', 0, 'Weapons Crate 3 - seen while Weapons and Warriors is taken'),
(32, 8, 414869, 0, 0, 48, 0, 445628, 0, 0, '', 0, 'Weapons Crate 3 - until it is taken');
