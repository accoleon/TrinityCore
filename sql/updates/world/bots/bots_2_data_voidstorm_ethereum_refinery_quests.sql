-- Ethereum Refinery (Voidstorm): First, The Shells (86530), Work Disruption (86531), A Cracked Holokey (86528),
-- Network Insecurity (86537) and Second, The Fuel (86538).
-- The givers. 235713 stands deeper in the refinery and takes First, The Shells back; the overlook's Lothraxion gives it.
-- The storyline's order (QuestLineXQuest of The Night's Veil; the links as the quest addons show them): the three quests of the
-- outer refinery open both quests of its depths, and those open A Naaru!.
-- "Stay awhile and listen to Lothraxion": the gossip starts the client's conversation (ConversationLine 78343), its end credits.
-- The Shadowguard and their elementals attack; their levels follow the zone's rares (levels 80 to 90). Money as looted there by a level 88.
-- The turret takes part only as the source of its explosion. The captive is freed by its spell click.
-- A Recommissioned Mech always holds an Empty Manacell; the ethereals hold one at times (the chance is an estimate).
-- Arcane Remnants: a Manacapturer gives 6 to 8, the object on the ground 8.
-- The Cracked Holokey starts its quest: Siphoners, Netherdrifters and Warders carry one (the chance is an estimate).
-- What is said, as heard at the refinery.
-- Abilities as listed for each creature (Wowhead); their timers are estimates. The four rescues of a player are answered in order.
-- Spawns: one creature per point seen in the area (Wowhead), moved up to a few yards apart; heights are the ground's. Facings, wandering
-- and the two minutes of respawn are estimates.

DELETE FROM `conditions` WHERE (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`) IN ((1, 236857, 241000), (1, 236859, 241000), (1, 237886, 241000), (13, 1, 1223179), (13, 1, 1223228), (15, 10235394, 0), (18, 235710, 1259069), (22, 1, 235710), (22, 1, 521829), (22, 1, 523393), (22, 1, 523395), (22, 1, 529752), (22, 2, 235710), (22, 3, 235710), (22, 4, 235710));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `Comment`) VALUES
(1, 236857, 241000, 0, 0, 2, 0, 241000, 1, 0, '', 1, 'Cracked Holokey - none carried'),
(1, 236857, 241000, 0, 0, 8, 0, 86536, 0, 0, '', 0, 'Cracked Holokey - after Reliable Enemies'),
(1, 236857, 241000, 0, 0, 14, 0, 86528, 0, 0, '', 0, 'Cracked Holokey - A Cracked Holokey not taken'),
(1, 236859, 241000, 0, 0, 2, 0, 241000, 1, 0, '', 1, 'Cracked Holokey - none carried'),
(1, 236859, 241000, 0, 0, 8, 0, 86536, 0, 0, '', 0, 'Cracked Holokey - after Reliable Enemies'),
(1, 236859, 241000, 0, 0, 14, 0, 86528, 0, 0, '', 0, 'Cracked Holokey - A Cracked Holokey not taken'),
(1, 237886, 241000, 0, 0, 2, 0, 241000, 1, 0, '', 1, 'Cracked Holokey - none carried'),
(1, 237886, 241000, 0, 0, 8, 0, 86536, 0, 0, '', 0, 'Cracked Holokey - after Reliable Enemies'),
(1, 237886, 241000, 0, 0, 14, 0, 86528, 0, 0, '', 0, 'Cracked Holokey - A Cracked Holokey not taken'),
(13, 1, 1223179, 0, 0, 51, 0, 5, 236857, 0, '', 0, 'Turret Explosion hits the refinery\'s creatures'),
(13, 1, 1223179, 0, 1, 51, 0, 5, 236859, 0, '', 0, 'Turret Explosion hits the refinery\'s creatures'),
(13, 1, 1223179, 0, 2, 51, 0, 5, 236860, 0, '', 0, 'Turret Explosion hits the refinery\'s creatures'),
(13, 1, 1223179, 0, 3, 51, 0, 5, 237886, 0, '', 0, 'Turret Explosion hits the refinery\'s creatures'),
(13, 1, 1223179, 0, 4, 51, 0, 5, 238581, 0, '', 0, 'Turret Explosion hits the refinery\'s creatures'),
(13, 1, 1223179, 0, 5, 51, 0, 5, 241040, 0, '', 0, 'Turret Explosion hits the refinery\'s creatures'),
(13, 1, 1223179, 0, 6, 51, 0, 5, 236093, 0, '', 0, 'Turret Explosion hits the refinery\'s creatures'),
(13, 1, 1223179, 0, 7, 51, 0, 5, 236863, 0, '', 0, 'Turret Explosion hits the refinery\'s creatures'),
(13, 1, 1223179, 0, 8, 51, 0, 5, 236864, 0, '', 0, 'Turret Explosion hits the refinery\'s creatures'),
(13, 1, 1223179, 0, 9, 51, 0, 5, 238588, 0, '', 0, 'Turret Explosion hits the refinery\'s creatures'),
(13, 1, 1223179, 0, 10, 51, 0, 5, 241041, 0, '', 0, 'Turret Explosion hits the refinery\'s creatures'),
(13, 1, 1223228, 0, 0, 51, 0, 5, 239465, 0, '', 0, 'Ping Nearby hits the Haywire Turret'),
(15, 10235394, 0, 0, 0, 9, 0, 86530, 0, 0, '', 0, 'Lothraxion - <Stay awhile and listen.> on First, The Shells'),
(15, 10235394, 0, 0, 0, 48, 0, 459674, 0, 0, '', 0, 'Lothraxion - <Stay awhile and listen.> until it was listened to'),
(18, 235710, 1259069, 0, 0, 9, 0, 86531, 0, 0, '', 0, 'Unraveling Captive - Release Captive on Work Disruption'),
(22, 1, 235710, 0, 0, 48, 0, 464330, 0, 0, '', 0, 'Unraveling Captive - line 1 at the rescue after 0'),
(22, 1, 521829, 1, 0, 9, 0, 86537, 0, 0, '', 0, 'Ethereal Console - the message on Network Insecurity'),
(22, 1, 523393, 1, 0, 9, 0, 86537, 0, 0, '', 0, 'Ethereal Console - the message on Network Insecurity'),
(22, 1, 523395, 1, 0, 9, 0, 86537, 0, 0, '', 0, 'Ethereal Console - the message on Network Insecurity'),
(22, 1, 529752, 1, 0, 9, 0, 86537, 0, 0, '', 0, 'Ethereal Console - the Tempest Keeper on Network Insecurity'),
(22, 1, 529752, 1, 0, 48, 0, 458700, 0, 0, '', 0, 'Ethereal Console - a Tempest Keeper of the player\'s own while the final message is missing'),
(22, 2, 235710, 0, 0, 48, 0, 464330, 0, 1, '', 0, 'Unraveling Captive - line 2 at the rescue after 1'),
(22, 3, 235710, 0, 0, 48, 0, 464330, 0, 2, '', 0, 'Unraveling Captive - line 3 at the rescue after 2'),
(22, 4, 235710, 0, 0, 48, 0, 464330, 0, 3, '', 0, 'Unraveling Captive - line 4 at the rescue after 3');

DELETE FROM `conversation_actors` WHERE `ConversationId`=978343;
INSERT INTO `conversation_actors` (`ConversationId`, `ConversationActorId`, `ConversationActorGuid`, `Idx`) VALUES
(978343, 978343, 99402031, 0),
(978343, 978344, 99910100, 1);

DELETE FROM `conversation_line_template` WHERE `Id` IN (78343, 78344, 78345, 78346, 78348, 78349, 78350, 78351, 78352, 85624, 85625);
INSERT INTO `conversation_line_template` (`Id`, `ActorIdx`) VALUES
(78343, 0),
(78344, 1),
(78345, 1),
(78346, 1),
(78348, 0),
(78349, 1),
(78350, 1),
(78351, 0),
(78352, 1),
(85624, 0),
(85625, 0);

DELETE FROM `conversation_template` WHERE `Id`=978343;
INSERT INTO `conversation_template` (`Id`, `FirstLineId`, `ScriptName`) VALUES
(978343, 78343, 'conversation_voidstorm_lothraxion_and_decimus');

DELETE FROM `creature` WHERE `guid` IN (99910100, 99910101, 99910102, 99910103, 99910104, 99910105, 99910106, 99910107, 99910108, 99910109, 99910110, 99910111, 99910112, 99910113, 99910114, 99910115, 99910116, 99910117, 99910118, 99910119, 99910120, 99910121, 99910122, 99910123, 99910124, 99910125, 99910126, 99910127, 99910128, 99910129, 99910130, 99910131, 99910132, 99910133, 99910134, 99910135, 99910136, 99910137, 99910138, 99910139, 99910140, 99910141, 99910142, 99910143, 99910144, 99910145, 99910146, 99910147, 99910148, 99910149, 99910150, 99910151, 99910152, 99910153, 99910154, 99910155, 99910156, 99910157, 99910158, 99910159, 99910160, 99910161, 99910162, 99910163, 99910164, 99910165, 99910166, 99910167, 99910168, 99910169, 99910170, 99910171, 99910172, 99910173, 99910174, 99910175, 99910176, 99910177, 99910178, 99910179, 99910180, 99910181, 99910182, 99910183, 99910184, 99910185, 99910186, 99910187, 99910188, 99910189, 99910190, 99910191, 99910192, 99910193, 99910194, 99910195, 99910196, 99910197, 99910198, 99910199, 99910200, 99910201, 99910202, 99910203, 99910204, 99910205, 99910206, 99910207, 99910208, 99910209, 99910210, 99910211, 99910212, 99910213, 99910214, 99910215, 99910216, 99910217, 99910218, 99910219, 99910220, 99910221, 99910222, 99910223, 99910224, 99910225, 99910226, 99910227, 99910228, 99910229, 99910230, 99910231, 99910232, 99910233, 99910234);
INSERT INTO `creature` (`guid`, `id`, `map`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99910100, 235392, 2771, 0, 713.9, 1068.9, -295.26, 3.1, 120, 0, 0),
(99910101, 235393, 2771, 0, 715.6, 1078.6, -295.48, 3.6, 120, 0, 0),
(99910102, 235714, 2771, 0, 205, 1118.5, -286.37, 3, 120, 0, 0),
(99910103, 235718, 2771, 0, 186.5, 1120.5, -286.69, 5.2, 120, 0, 0),
(99910104, 236857, 2771, 1, 502.5, 1345.4, -312.11, 4.01, 120, 0, 0),
(99910105, 236857, 2771, 1, 556.8, 1243.6, -331.85, 0.84, 120, 0, 0),
(99910106, 236857, 2771, 1, 461.8, 1162.3, -375.54, 1.03, 120, 0, 0),
(99910107, 236857, 2771, 1, 611, 1141.9, -335.87, 4.7, 120, 0, 0),
(99910108, 236857, 2771, 1, 597.4, 1141.9, -337.23, 2.55, 120, 0, 0),
(99910109, 236857, 2771, 1, 678.8, 1121.6, -322.6, 3.08, 120, 0, 0),
(99910110, 236857, 2771, 1, 488.9, 1101.2, -379.54, 2.6, 120, 0, 0),
(99910111, 236857, 2771, 1, 353.3, 1101.2, -343.68, 1.16, 120, 0, 0),
(99910112, 236857, 2771, 1, 380.4, 1070.7, -348.09, 3.59, 120, 0, 0),
(99910113, 236857, 2771, 1, 611, 1040.2, -343.68, 5.71, 120, 0, 0),
(99910114, 236857, 2771, 1, 597.4, 1040.2, -338.71, 1.46, 120, 0, 0),
(99910115, 236857, 2771, 1, 366.9, 958.8, -349.35, 2.47, 120, 0, 0),
(99910116, 236859, 2771, 1, 136.3, 1426.8, -364.57, 0.21, 120, 0, 0),
(99910117, 236859, 2771, 1, 129.5, 1426.8, -373.73, 3.48, 120, 0, 0),
(99910118, 236859, 2771, 1, 129.5, 1355.5, -356.91, 2.22, 120, 0, 0),
(99910119, 236859, 2771, 1, 149.9, 1325, -379.44, 1.04, 120, 0, 0),
(99910120, 236859, 2771, 1, 488.9, 1314.9, -340.85, 3.89, 120, 0, 0),
(99910121, 236859, 2771, 1, 502.5, 1264, -365.85, 4.29, 120, 0, 0),
(99910122, 236859, 2771, 1, 326.2, 1223.3, -351.11, 2.89, 120, 0, 0),
(99910123, 236859, 2771, 1, 353.3, 1203, -349.41, 4.95, 120, 0, 0),
(99910124, 236859, 2771, 1, 570.3, 1182.6, -341.29, 1.77, 120, 0, 0),
(99910125, 236859, 2771, 1, 705.9, 1162.3, -317.76, 5.54, 120, 0, 0),
(99910126, 236859, 2771, 1, 394, 1141.9, -368.52, 5.43, 120, 0, 0),
(99910127, 236859, 2771, 1, 285.5, 1111.4, -325.17, 1.19, 120, 0, 0),
(99910128, 236859, 2771, 1, 611, 1101.2, -341.79, 3.58, 120, 0, 0),
(99910129, 236859, 2771, 1, 492.87, 1100.74, -379.81, 2.31, 120, 0, 0),
(99910130, 236859, 2771, 1, 461.8, 1101.2, -379.22, 3.16, 120, 0, 0),
(99910131, 236859, 2771, 1, 488.9, 1080.9, -380.53, 5.63, 120, 0, 0),
(99910132, 236859, 2771, 1, 611, 1060.5, -343.87, 2.63, 120, 0, 0),
(99910133, 236859, 2771, 1, 597.4, 1060.5, -342.29, 3.85, 120, 0, 0),
(99910134, 236859, 2771, 1, 394, 1040.2, -348.82, 1.69, 120, 0, 0),
(99910135, 236860, 2771, 0, 323.04, 1225.83, -350.71, 1.37, 120, 0, 0),
(99910136, 236860, 2771, 0, 414.3, 1203, -351.23, 0.56, 120, 0, 0),
(99910137, 236860, 2771, 0, 339.8, 1203, -350.13, 0.43, 120, 0, 0),
(99910138, 236860, 2771, 0, 116, 1172.4, -235.73, 4.75, 120, 0, 0),
(99910139, 236860, 2771, 0, 407.6, 1162.3, -364.21, 5.23, 120, 0, 0),
(99910140, 236860, 2771, 0, 597.81, 1137.92, -337.02, 1.11, 120, 0, 0),
(99910141, 236860, 2771, 0, 397.64, 1143.55, -368.21, 0.31, 120, 0, 0),
(99910142, 236860, 2771, 0, 299.1, 1141.9, -327.86, 0.72, 120, 0, 0),
(99910143, 236860, 2771, 0, 607.79, 1103.58, -341.15, 1.74, 120, 0, 0),
(99910144, 236860, 2771, 0, 611, 1080.9, -343.78, 4.71, 120, 0, 0),
(99910145, 236860, 2771, 0, 407.6, 938.5, -358.54, 4.61, 120, 0, 0),
(99910146, 236860, 2771, 0, 394, 918.1, -349.45, 5.99, 120, 0, 0),
(99910147, 237886, 2771, 1, 421.1, 1203, -351.59, 3.88, 120, 0, 0),
(99910148, 237886, 2771, 1, 421.1, 1182.6, -355.01, 2.97, 120, 0, 0),
(99910149, 237886, 2771, 1, 611, 1162.3, -334.27, 4.74, 120, 0, 0),
(99910150, 237886, 2771, 1, 597.4, 1162.3, -337.12, 3.96, 120, 0, 0),
(99910151, 237886, 2771, 1, 692.4, 1141.9, -322.82, 0.76, 120, 0, 0),
(99910152, 237886, 2771, 1, 488.9, 1141.9, -379.44, 4.35, 120, 0, 0),
(99910153, 237886, 2771, 1, 434.7, 1060.5, -368.71, 4.3, 120, 0, 0),
(99910154, 237886, 2771, 1, 624.6, 1040.2, -344.57, 2.46, 120, 0, 0),
(99910155, 237886, 2771, 1, 543.2, 1019.8, -368.87, 1.55, 120, 0, 0),
(99910156, 237886, 2771, 1, 488.9, 1019.8, -372.42, 5.41, 120, 0, 0),
(99910157, 237886, 2771, 1, 380.4, 999.5, -348.88, 1.99, 120, 0, 0),
(99910158, 238581, 2771, 0, 516.1, 1304.7, -344.03, 3.79, 120, 6, 1),
(99910159, 238581, 2771, 0, 556.8, 1264, -332.7, 0.99, 120, 6, 1),
(99910160, 238581, 2771, 0, 434.7, 1223.3, -353.14, 1.7, 120, 6, 1),
(99910161, 238581, 2771, 0, 516.1, 1203, -364.56, 0.49, 120, 6, 1),
(99910162, 238581, 2771, 0, 556.8, 1182.6, -344.26, 1.03, 120, 6, 1),
(99910163, 238581, 2771, 0, 295.28, 1140.73, -328.16, 0.5, 120, 6, 1),
(99910164, 238581, 2771, 0, 674.83, 1122.43, -324.84, 0.39, 120, 6, 1),
(99910165, 238581, 2771, 0, 665.2, 1121.6, -324.27, 2.22, 120, 6, 1),
(99910166, 238581, 2771, 0, 502.5, 1101.2, -379.74, 1.16, 120, 6, 1),
(99910167, 238581, 2771, 0, 350.52, 1104.08, -343.5, 3.84, 120, 6, 1),
(99910168, 238581, 2771, 0, 516.1, 1080.9, -379.38, 3.35, 120, 6, 1),
(99910169, 238581, 2771, 0, 612.21, 1064.37, -343.85, 1.35, 120, 6, 1),
(99910170, 238581, 2771, 0, 597.09, 1064.54, -343.1, 2.82, 120, 6, 1),
(99910171, 238581, 2771, 0, 434.7, 999.5, -371.41, 4.86, 120, 6, 1),
(99910172, 238581, 2771, 0, 339.8, 999.5, -343.13, 5.34, 120, 6, 1),
(99910173, 238581, 2771, 0, 369.39, 955.67, -349.66, 6.01, 120, 6, 1),
(99910174, 235710, 2771, 0, 543.2, 1264, -331.33, 3.83, 60, 0, 0),
(99910175, 235710, 2771, 0, 461.8, 1264, -352.31, 0.87, 60, 0, 0),
(99910176, 235710, 2771, 0, 475.4, 1243.6, -361.13, 4.37, 60, 0, 0),
(99910177, 235710, 2771, 0, 353.3, 1182.6, -351.58, 2.25, 60, 0, 0),
(99910178, 235710, 2771, 0, 464.65, 1165.11, -375.62, 5.04, 60, 0, 0),
(99910179, 235710, 2771, 0, 484.76, 1101.92, -379.72, 1.23, 60, 0, 0),
(99910180, 235710, 2771, 0, 492.49, 1021.67, -371.9, 3.74, 60, 0, 0),
(99910181, 235710, 2771, 0, 343.56, 998.13, -343.21, 6.04, 60, 0, 0),
(99910182, 235710, 2771, 0, 339.8, 979.1, -338.19, 4.34, 60, 0, 0),
(99910183, 241040, 2771, 0, 461.47, 1158.26, -375.9, 4.47, 120, 0, 0),
(99910184, 241040, 2771, 0, 488.43, 1097.13, -379.81, 1.15, 120, 0, 0),
(99910185, 241040, 2771, 0, 543.2, 1080.9, -377.74, 3.94, 120, 0, 0),
(99910186, 241040, 2771, 0, 502.5, 1080.9, -379.99, 3.63, 120, 0, 0),
(99910187, 236093, 2771, 0, 326.2, 1447.1, -306.19, 4.67, 120, 0, 0),
(99910188, 236093, 2771, 0, 217.7, 1426.8, -378.23, 2.2, 120, 0, 0),
(99910189, 236093, 2771, 0, 136.3, 1406.4, -362.1, 6.15, 120, 0, 0),
(99910190, 236093, 2771, 0, 136.3, 1386.1, -364.6, 1.03, 120, 0, 0),
(99910191, 236093, 2771, 0, 122.8, 1386.1, -363.19, 2.15, 120, 0, 0),
(99910192, 236093, 2771, 0, 271.9, 1365.7, -351.06, 4.33, 120, 0, 0),
(99910193, 236093, 2771, 0, 258.4, 1365.7, -348.65, 3.39, 120, 0, 0),
(99910194, 236093, 2771, 0, 149.9, 1243.6, -305.32, 0.41, 120, 0, 0),
(99910195, 236093, 2771, 0, 177, 1182.6, -311.79, 1.97, 120, 0, 0),
(99910196, 236863, 2771, 0, 231.2, 1447.1, -377.99, 0.64, 120, 6, 1),
(99910197, 236863, 2771, 0, 380.4, 1406.4, -327.08, 1.88, 120, 6, 1),
(99910198, 236863, 2771, 0, 353.3, 1365.7, -351.34, 2.27, 120, 6, 1),
(99910199, 236863, 2771, 0, 312.6, 1365.7, -350.86, 2.84, 120, 6, 1),
(99910200, 236863, 2771, 0, 177, 1365.7, -377.47, 0.61, 120, 6, 1),
(99910201, 236863, 2771, 0, 271.9, 1264, -351.88, 0.82, 120, 6, 1),
(99910202, 236863, 2771, 0, 258.4, 1264, -357.72, 3.98, 120, 6, 1),
(99910203, 236863, 2771, 0, 177, 1243.6, -304.71, 2.29, 120, 6, 1),
(99910204, 236864, 2771, 0, 271.9, 1528.5, -345.35, 1.31, 120, 6, 1),
(99910205, 236864, 2771, 0, 328.07, 1443.51, -306.06, 5.7, 120, 6, 1),
(99910206, 236864, 2771, 0, 213.98, 1425.32, -378.23, 4.01, 120, 6, 1),
(99910207, 236864, 2771, 0, 366.9, 1406.4, -329.07, 6.02, 120, 6, 1),
(99910208, 236864, 2771, 0, 407.6, 1365.7, -345.27, 3.8, 120, 6, 1),
(99910209, 236864, 2771, 0, 380.4, 1365.7, -349.96, 2.3, 120, 6, 1),
(99910210, 236864, 2771, 0, 268.29, 1363.86, -351.05, 0.47, 120, 6, 1),
(99910211, 236864, 2771, 0, 230.06, 1328.42, -362.72, 6.03, 120, 6, 1),
(99910212, 236864, 2771, 0, 285.5, 1284.3, -350.16, 5.44, 120, 6, 1),
(99910213, 236864, 2771, 0, 190.6, 1243.6, -305.17, 2.34, 120, 6, 1),
(99910214, 238588, 2771, 1, 421.1, 1345.4, -349.93, 0.94, 120, 0, 0),
(99910215, 238588, 2771, 1, 312.6, 1345.4, -352.2, 5.25, 120, 0, 0),
(99910216, 238588, 2771, 1, 244.8, 1325, -362.88, 0.14, 120, 0, 0),
(99910217, 238588, 2771, 1, 299.1, 1264, -350.8, 2.79, 120, 0, 0),
(99910218, 238588, 2771, 1, 163.4, 1243.6, -304.81, 1.49, 120, 0, 0),
(99910219, 238588, 2771, 1, 190.6, 1182.6, -311.36, 2.27, 120, 0, 0),
(99910220, 241041, 2771, 1, 258.4, 1559, -375.96, 3.29, 120, 0, 0),
(99910221, 241041, 2771, 1, 319.4, 1518.3, -302.42, 1.04, 120, 0, 0),
(99910222, 241041, 2771, 1, 271.9, 1447.1, -373.3, 4.85, 120, 0, 0),
(99910223, 241041, 2771, 1, 258.4, 1447.1, -375.69, 3.13, 120, 0, 0),
(99910224, 241041, 2771, 1, 308.79, 1364.34, -351.57, 2.24, 120, 0, 0),
(99910225, 241041, 2771, 1, 190.6, 1365.7, -378.86, 4.48, 120, 0, 0),
(99910226, 241041, 2771, 1, 246.32, 1328.7, -362.31, 5.8, 120, 0, 0),
(99910227, 241041, 2771, 1, 448.2, 1304.7, -351.87, 2.81, 120, 0, 0),
(99910228, 241041, 2771, 1, 244.8, 1284.3, -357.51, 4.88, 120, 0, 0),
(99910229, 241041, 2771, 1, 339.8, 1264, -342.76, 0.28, 120, 0, 0),
(99910230, 241041, 2771, 1, 326.2, 1243.6, -343.85, 0.35, 120, 0, 0),
(99910231, 239465, 2771, 0, 556.8, 1223.3, -330.65, 0.28, 120, 0, 0),
(99910232, 239465, 2771, 0, 590.7, 1121.6, -334.34, 2.8, 120, 0, 0),
(99910233, 239465, 2771, 0, 336.4, 1099, -342.3, 1.26, 120, 0, 0),
(99910234, 239465, 2771, 0, 396.7, 1044.3, -349.29, 3.09, 120, 0, 0);

DELETE FROM `creature_loot_template` WHERE `ItemType`=0 AND (`Entry`, `Item`) IN ((236093, 237744), (236857, 237380), (236857, 241000), (236859, 237380), (236859, 241000), (237886, 237380), (237886, 241000));
INSERT INTO `creature_loot_template` (`Entry`, `ItemType`, `Item`, `Chance`, `QuestRequired`, `MinCount`, `MaxCount`, `Comment`) VALUES
(236093, 0, 237744, 100, 1, 6, 8, 'LoreWalker quest item drop (gen_lw_quest_item_creature_loot.py)'),
(236857, 0, 237380, 50, 1, 1, 1, 'LoreWalker quest item drop (gen_lw_quest_item_creature_loot.py)'),
(236857, 0, 241000, 35, 0, 1, 1, 'Cracked Holokey'),
(236859, 0, 237380, 50, 1, 1, 1, 'LoreWalker quest item drop (gen_lw_quest_item_creature_loot.py)'),
(236859, 0, 241000, 35, 0, 1, 1, 'Cracked Holokey'),
(237886, 0, 237380, 50, 1, 1, 1, 'LoreWalker quest item drop (gen_lw_quest_item_creature_loot.py)'),
(237886, 0, 241000, 35, 0, 1, 1, 'Cracked Holokey');

UPDATE `creature_template` SET `faction`=14, `AIName`='SmartAI' WHERE `entry` IN (235388, 236093, 236857, 236859, 236860, 236864, 237886, 238581, 238588, 241040, 241041, 248697);
UPDATE `creature_template` SET `faction`=35, `npcflag`=2, `AIName`='SmartAI' WHERE `entry` IN (235389, 235717);
UPDATE `creature_template` SET `faction`=35, `npcflag`=3, `AIName`='SmartAI' WHERE `entry`=235394;
UPDATE `creature_template` SET `faction`=1665, `AIName`='SmartAI' WHERE `entry`=235647;
UPDATE `creature_template` SET `faction`=35, `npcflag`=16777216, `unit_flags`=768, `AIName`='SmartAI' WHERE `entry`=235710;
UPDATE `creature_template` SET `faction`=14 WHERE `entry`=236863;
UPDATE `creature_template` SET `faction`=35, `unit_flags`=33554944, `AIName`='SmartAI' WHERE `entry`=239465;

DELETE FROM `creature_template_addon` WHERE `entry`=235710;
INSERT INTO `creature_template_addon` (`entry`, `auras`) VALUES
(235710, '1246795');

DELETE FROM `creature_template_difficulty` WHERE `Entry` IN (235388, 235647, 235710, 236093, 236857, 236859, 236860, 236863, 236864, 237886, 238581, 238588, 239465, 241040, 241041, 248697);
INSERT INTO `creature_template_difficulty` (`Entry`, `DifficultyID`, `ContentTuningID`, `HealthScalingExpansion`, `HealthModifier`, `CreatureDifficultyID`, `TypeFlags`, `LootID`, `GoldMin`, `GoldMax`) VALUES
(235388, 0, 3321, 11, 5, 314167, 2147483648, 235388, 0, 0),
(235647, 0, 3321, 11, 10, 314430, 0, 0, 0, 0),
(235710, 0, 3321, 11, 1, 314493, 0, 0, 0, 0),
(236093, 0, 3321, 11, 2, 314895, 0, 236093, 10000, 48000),
(236857, 0, 3321, 11, 1, 315759, 0, 236857, 10000, 48000),
(236859, 0, 3321, 11, 1, 315761, 0, 236859, 10000, 48000),
(236860, 0, 3321, 11, 2, 315762, 0, 236860, 10000, 48000),
(236863, 0, 3321, 11, 0.3, 315765, 0, 236863, 0, 0),
(236864, 0, 3321, 11, 1, 315766, 0, 236864, 0, 0),
(237886, 0, 3321, 11, 1, 316829, 0, 237886, 10000, 48000),
(238581, 0, 3321, 11, 2, 317652, 0, 238581, 0, 0),
(238588, 0, 3321, 11, 1, 317659, 0, 238588, 10000, 48000),
(239465, 0, 3321, 11, 1, 318607, 0, 0, 0, 0),
(241040, 0, 3321, 11, 5, 320280, 0, 241040, 0, 0),
(241041, 0, 3321, 11, 1, 320281, 0, 241041, 10000, 48000),
(248697, 0, 3321, 11, 0.5, 328258, 0, 0, 0, 0);

DELETE FROM `creature_template_gossip` WHERE `CreatureID`=235394;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(235394, 10235394);

DELETE FROM `creature_text` WHERE `CreatureID` IN (235388, 235389, 235393, 235647, 235710, 235713, 235714, 235717, 236860, 242619, 242620);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Probability`, `Emote`, `comment`) VALUES
(235388, 0, 0, 'More power. All will become Void.', 12, 100, 1, 'Tempest Keeper'),
(235389, 0, 0, 'We\'ll secure the canisters and disrupt their operations. Stay close, Arator.', 12, 100, 1, 'Alleria Windrunner'),
(235393, 0, 0, 'I was about to say the same to you.', 12, 100, 1, 'Arator'),
(235647, 0, 0, 'Burn in the Light, wretch!', 12, 100, 1, 'Lothraxion'),
(235647, 1, 0, 'The Light prevails. I expect Decimus puts up even less of a fight.', 12, 100, 1, 'Lothraxion'),
(235710, 0, 0, 'The Void devours its own. We have nothing left.', 12, 100, 1, 'Unraveling Captive'),
(235710, 1, 0, 'Is this what you wanted, Salhadaar?', 12, 100, 1, 'Unraveling Captive'),
(235710, 2, 0, 'Xal\'atath has taken control. Our people are lost.', 12, 100, 1, 'Unraveling Captive'),
(235710, 3, 0, 'A mortal savior, here? Then all is not lost.', 12, 100, 1, 'Unraveling Captive'),
(235713, 0, 0, 'They\'ve taken a naaru prisoner? We cannot allow these monsters to possess a being of pure Light!', 12, 100, 1, 'Lothraxion'),
(235714, 0, 0, 'You live up to your legend, mother.', 12, 100, 1, 'Arator'),
(235717, 0, 0, 'And you fight well. But don\'t be in a rush to make your own.', 12, 100, 1, 'Alleria Windrunner'),
(236860, 0, 0, 'I fade away.', 12, 100, 1, 'Devouring Enforcer'),
(242619, 0, 0, 'Such ingratitude is unbecoming of you, Salhadaar. I have provided you with a rare gift. An opportunity to prove your right to rule.', 12, 100, 1, 'Echo-Missive of Xal\'atath'),
(242619, 1, 0, 'Oh, there\'s no "trap" to be sprung here. You need merely succeed at your task, and all will be well. For both you... and your people.', 12, 100, 1, 'Echo-Missive of Xal\'atath'),
(242619, 2, 0, 'Then it would be in your best interest to eliminate her, wouldn\'t it? You\'ve let her scurry around for far too long as it is.', 12, 100, 1, 'Echo-Missive of Xal\'atath'),
(242620, 0, 0, 'This is not what I was promised. We toil endlessly while your monsters monitor our every move.', 12, 100, 1, 'Echo-Missive of Salhadaar'),
(242620, 1, 0, 'Do you think I cannot see the trap you have set? The peril that now faces my people should our operation at Mid\'Ar fail?', 12, 100, 1, 'Echo-Missive of Salhadaar'),
(242620, 2, 0, 'The Shadowguard risk everything to strengthen the Devouring Host. Should Windrunner discover what we are doing--', 12, 100, 1, 'Echo-Missive of Salhadaar'),
(242620, 3, 0, 'Windrunner will not prevent me from turning the naaru to the Void. I will claim the power I was promised!', 12, 100, 1, 'Echo-Missive of Salhadaar');

DELETE FROM `gameobject` WHERE `guid` IN (99910100, 99910101, 99910102, 99910103, 99910104, 99910105, 99910106, 99910107, 99910108, 99910109, 99910110, 99910111, 99910112, 99910113, 99910114, 99910115, 99910116, 99910117, 99910118, 99910119, 99910120, 99910121, 99910122, 99910123, 99910124, 99910125, 99910126, 99910127, 99910128);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99910100, 509568, 2771, 556.8, 1223.3, -331.15, 3.05, 0.9989515, 0.0457803, 120, 255, 1),
(99910101, 509568, 2771, 590.7, 1121.6, -334.84, 4.6, 0.7457052, -0.666276, 120, 255, 1),
(99910102, 509568, 2771, 336.4, 1099, -342.8, 0.8, 0.3894183, 0.921061, 120, 255, 1),
(99910103, 509568, 2771, 396.7, 1044.3, -349.79, 1.61, 0.7208306, 0.6931112, 120, 255, 1),
(99910104, 527969, 2771, 434.7, 1294.5, -350.09, 1.5, 0.6816388, 0.7316889, 120, 255, 1),
(99910105, 527969, 2771, 384.5, 1208, -350.25, 0.15, 0.0749297, 0.9971888, 120, 255, 1),
(99910106, 527969, 2771, 638.1, 1080.9, -340.19, 3.8, 0.9463001, -0.3232896, 120, 255, 1),
(99910107, 527969, 2771, 540, 994.4, -366.65, 5.57, 0.3490833, -0.9370917, 120, 255, 1),
(99910108, 528315, 2771, 482.2, 1243.6, -366.55, 4.26, 0.8476778, -0.5305113, 120, 255, 1),
(99910109, 528316, 2771, 488.9, 1121.6, -379.48, 1.16, 0.5480239, 0.8364626, 120, 255, 1),
(99910110, 521829, 2771, 227.86, 1325.03, -362.72, 3.66, 0.9665944, -0.2563109, 30, 255, 1),
(99910111, 523393, 2771, 124.78, 1394.2, -363.27, 1.32, 0.6131169, 0.7899922, 30, 255, 1),
(99910112, 523395, 2771, 272.62, 1378.94, -351.17, 0.12, 0.059964, 0.9982005, 30, 255, 1),
(99910113, 529752, 2771, 368.91, 1283.32, -343.44, 1.6, 0.7173561, 0.6967067, 30, 255, 1),
(99910114, 504349, 2771, 286.1, 1169.4, -329.3, 4.89, 0.6416079, -0.7670328, 120, 255, 1),
(99910115, 528315, 2771, 486.2, 1242.72, -366.91, 4.43, 0.7995783, -0.6005619, 120, 255, 1),
(99910116, 528316, 2771, 485.14, 1120.1, -379.51, 5.52, 0.372399, -0.9280727, 120, 255, 1),
(99910117, 526844, 2771, 387.2, 1559, -306.49, 5.57, 0.3490833, -0.9370917, 120, 255, 1),
(99910118, 526844, 2771, 258.4, 1508.1, -345.73, 4.78, 0.6828032, -0.7306023, 120, 255, 1),
(99910119, 526844, 2771, 326.2, 1436.9, -305.87, 3.7, 0.9612752, -0.2755902, 120, 255, 1),
(99910120, 526844, 2771, 407.6, 1426.8, -299.91, 2.8, 0.9854497, 0.1699671, 120, 255, 1),
(99910121, 526844, 2771, 400.8, 1426.8, -299.4, 4.41, 0.8055438, -0.5925362, 120, 255, 1),
(99910122, 526844, 2771, 210.9, 1416.6, -378.23, 3.54, 0.9802245, -0.1978888, 120, 255, 1),
(99910123, 526844, 2771, 197.3, 1416.6, -378.23, 1.25, 0.5850973, 0.8109631, 120, 255, 1),
(99910124, 526844, 2771, 312.6, 1335.2, -351.12, 5.78, 0.2489468, -0.9685172, 120, 255, 1),
(99910125, 526844, 2771, 373.7, 1304.7, -343.44, 2.15, 0.8795902, 0.4757322, 120, 255, 1),
(99910126, 526844, 2771, 265.2, 1304.7, -355.88, 3.44, 0.9888898, -0.1486507, 120, 255, 1),
(99910127, 526844, 2771, 346.5, 1284.3, -343.44, 3.59, 0.9749715, -0.22233, 120, 255, 1),
(99910128, 526844, 2771, 153.57, 1241.88, -305.17, 2.06, 0.857299, 0.5148188, 120, 255, 1);

DELETE FROM `gameobject_loot_template` WHERE `Entry`=526844;
INSERT INTO `gameobject_loot_template` (`Entry`, `ItemType`, `Item`, `QuestRequired`, `MinCount`, `MaxCount`, `Comment`) VALUES
(526844, 0, 237744, 1, 8, 8, 'Arcane Remnant');

DELETE FROM `gameobject_queststarter` WHERE `id`=504349;
INSERT INTO `gameobject_queststarter` (`id`, `quest`) VALUES
(504349, 86528);

UPDATE `gameobject_template` SET `AIName`='SmartGameObjectAI' WHERE `entry` IN (521829, 523393, 523395, 529752);
UPDATE `gameobject_template` SET `Data1`=526844 WHERE `entry`=526844;

DELETE FROM `gossip_menu` WHERE `MenuID`=10235394;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(10235394, 10235394);

DELETE FROM `gossip_menu_option` WHERE `MenuID`=10235394;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`, `Flags`) VALUES
(10235394, 10235394, 0, '<Stay awhile and listen.>', 1);

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry`=235710;
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`) VALUES
(235710, 1259069, 1);

DELETE FROM `npc_text` WHERE `ID`=10235394;
INSERT INTO `npc_text` (`ID`, `Probability0`, `BroadcastTextID0`) VALUES
(10235394, 1, 297404);

DELETE FROM `quest_template_addon` WHERE `ID` IN (86528, 86530, 86531, 86537, 86538, 86539);
INSERT INTO `quest_template_addon` (`ID`, `PrevQuestID`, `ExclusiveGroup`) VALUES
(86528, 86536, -86528),
(86530, 86536, -86528),
(86531, 86536, -86528),
(86537, 86528, -86537),
(86538, 86528, -86537),
(86539, 86537, 0);

DELETE FROM `smart_scripts` WHERE (`entryorguid`, `source_type`) IN ((235388, 0), (235389, 0), (235394, 0), (235647, 0), (235710, 0), (235717, 0), (236093, 0), (236857, 0), (236859, 0), (236860, 0), (236864, 0), (237886, 0), (238581, 0), (238588, 0), (239465, 0), (241040, 0), (241041, 0), (248697, 0), (521829, 1), (523393, 1), (523395, 1), (529752, 1), (23538900, 9), (23571700, 9), (23571701, 9), (52182900, 9), (52339300, 9), (52339500, 9));
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_chance`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param5`, `target_type`, `target_param1`, `target_param2`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(235388, 0, 0, 1, 54, 100, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 'Tempest Keeper - On Just Summoned - Talk'),
(235388, 0, 1, 0, 61, 100, 0, 0, 0, 0, 12, 235647, 4, 15000, 1, 1, 0, 0, -7, 3, 0, 0, 'Tempest Keeper - On link - Summon Lothraxion'),
(235388, 0, 2, 0, 0, 100, 3000, 5000, 9000, 13000, 11, 1252802, 4096, 0, 0, 2, 0, 0, 0, 0, 0, 0, 'Tempest Keeper - In Combat - Cast \'Expunging Strike\''),
(235388, 0, 3, 0, 0, 100, 7000, 10000, 18000, 24000, 11, 1252095, 4096, 0, 0, 2, 0, 0, 0, 0, 0, 0, 'Tempest Keeper - In Combat - Cast \'Curse of Dread\''),
(235388, 0, 4, 0, 6, 100, 0, 0, 0, 0, 1, 1, 0, 0, 0, 19, 235647, 60, 0, 0, 0, 0, 'Tempest Keeper - On Death - Lothraxion speaks'),
(235389, 0, 0, 0, 19, 100, 86531, 0, 0, 0, 80, 23538900, 2, 0, 0, 1, 0, 0, 0, 0, 0, 0, 'Alleria Windrunner - On Work Disruption accepted - Talk with Arator'),
(235394, 0, 0, 1, 62, 100, 10235394, 0, 0, 0, 143, 978343, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 'Lothraxion - On gossip select - Start the conversation with Decimus'),
(235394, 0, 1, 0, 61, 100, 0, 0, 0, 0, 72, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 'Lothraxion - On link - Close gossip'),
(235647, 0, 0, 0, 54, 100, 0, 0, 0, 0, 49, 0, 0, 0, 0, 19, 235388, 40, 0, 0, 0, 0, 'Lothraxion - On Just Summoned - Attack the Tempest Keeper'),
(235647, 0, 1, 0, 4, 100, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 'Lothraxion - On Aggro - Talk'),
(235710, 0, 0, 0, 8, 100, 1259069, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 'Unraveling Captive - On Spellhit \'Release Captive\' - Talk to a player\'s first rescue'),
(235710, 0, 1, 0, 8, 100, 1259069, 0, 0, 0, 1, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 'Unraveling Captive - On Spellhit \'Release Captive\' - Talk to a player\'s second rescue'),
(235710, 0, 2, 0, 8, 100, 1259069, 0, 0, 0, 1, 2, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 'Unraveling Captive - On Spellhit \'Release Captive\' - Talk to a player\'s third rescue'),
(235710, 0, 3, 0, 8, 100, 1259069, 0, 0, 0, 1, 3, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 'Unraveling Captive - On Spellhit \'Release Captive\' - Talk to a player\'s fourth rescue'),
(235710, 0, 4, 5, 8, 100, 1259069, 0, 0, 0, 28, 1246795, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 'Unraveling Captive - On Spellhit \'Release Captive\' - Remove the prison'),
(235710, 0, 5, 6, 61, 100, 0, 0, 0, 0, 33, 235710, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 'Unraveling Captive - On link - Quest credit'),
(235710, 0, 6, 7, 61, 100, 0, 0, 0, 0, 83, 16777216, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 'Unraveling Captive - On link - Remove the spell click'),
(235710, 0, 7, 0, 61, 100, 0, 0, 0, 0, 41, 6000, 60, 0, 0, 1, 0, 0, 0, 0, 0, 0, 'Unraveling Captive - On link - Despawn, respawn in a minute'),
(235710, 0, 8, 0, 11, 100, 0, 0, 0, 0, 82, 16777216, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 'Unraveling Captive - On Respawn - Add the spell click'),
(235717, 0, 0, 0, 20, 100, 86531, 0, 0, 0, 80, 23571700, 2, 0, 0, 1, 0, 0, 0, 0, 0, 0, 'Alleria Windrunner - On Work Disruption rewarded - Talk with Arator'),
(235717, 0, 1, 0, 20, 100, 86537, 0, 0, 0, 80, 23571701, 2, 0, 0, 1, 0, 0, 0, 0, 0, 0, 'Alleria Windrunner - On Network Insecurity rewarded - The final message'),
(236093, 0, 0, 0, 0, 100, 0, 1000, 3000, 4500, 11, 1246881, 4096, 0, 0, 2, 0, 0, 0, 0, 0, 0, 'Forge Manacapturer - In Combat - Cast \'Umbra Bolt\''),
(236093, 0, 1, 0, 0, 100, 5000, 8000, 15000, 20000, 11, 1246914, 4096, 0, 0, 2, 0, 0, 0, 0, 0, 0, 'Forge Manacapturer - In Combat - Cast \'Binding Hex\''),
(236857, 0, 0, 0, 0, 100, 0, 1000, 3000, 4500, 11, 1246881, 4096, 0, 0, 2, 0, 0, 0, 0, 0, 0, 'Manaforge Siphoner - In Combat - Cast \'Umbra Bolt\''),
(236859, 0, 0, 0, 0, 100, 3000, 6000, 18000, 24000, 11, 1246945, 4096, 0, 0, 1, 0, 0, 0, 0, 0, 0, 'Manaforge Netherdrifter - In Combat - Cast \'Arm Arcano Emitter\''),
(236860, 0, 0, 0, 4, 100, 0, 0, 0, 0, 11, 1251586, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 'Devouring Enforcer - On Aggro - Cast \'Umbral Shell\''),
(236860, 0, 1, 0, 0, 100, 5000, 8000, 9000, 13000, 11, 1251645, 4096, 0, 0, 2, 0, 0, 0, 0, 0, 0, 'Devouring Enforcer - In Combat - Cast \'Shadow Slam\''),
(236860, 0, 2, 0, 6, 30, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 'Devouring Enforcer - On Death - Talk'),
(236864, 0, 0, 0, 0, 100, 4000, 7000, 14000, 19000, 11, 1253614, 4096, 0, 0, 2, 0, 0, 0, 0, 0, 0, 'Conflux Monstrosity - In Combat - Cast \'Arcane Deluge\''),
(237886, 0, 0, 0, 0, 100, 3000, 6000, 18000, 24000, 11, 1246945, 4096, 0, 0, 1, 0, 0, 0, 0, 0, 0, 'Manaforge Warder - In Combat - Cast \'Arm Arcano Emitter\''),
(238581, 0, 0, 0, 0, 100, 3000, 6000, 14000, 19000, 11, 1230608, 4096, 0, 0, 2, 0, 0, 0, 0, 0, 0, 'Recommissioned Mech - In Combat - Cast \'Dazing Gauntlet\''),
(238581, 0, 1, 0, 0, 100, 8000, 11000, 17000, 23000, 11, 1230619, 4096, 0, 0, 1, 0, 0, 0, 0, 0, 0, 'Recommissioned Mech - In Combat - Cast \'Crushing Stomp\''),
(238581, 0, 2, 0, 83, 100, 1230619, 0, 0, 0, 11, 1230634, 2, 0, 0, 1, 0, 0, 0, 0, 0, 0, 'Recommissioned Mech - On Spell \'Crushing Stomp\' - Cast \'Crushing Stomp\''),
(238588, 0, 0, 0, 0, 100, 3000, 6000, 18000, 24000, 11, 1246945, 4096, 0, 0, 1, 0, 0, 0, 0, 0, 0, 'Manaforge Engineer - In Combat - Cast \'Arm Arcano Emitter\''),
(239465, 0, 0, 0, 8, 100, 1223228, 0, 0, 0, 11, 1223238, 2, 0, 0, 1, 0, 0, 0, 0, 0, 0, 'Haywire Turret - On Spellhit \'Ping Nearby\' - Cast \'Haywire Explosion\''),
(241040, 0, 0, 0, 0, 100, 4000, 7000, 13000, 18000, 11, 1251682, 4096, 0, 0, 2, 0, 0, 0, 0, 0, 0, 'Netherbreaker - In Combat - Cast \'Null Strike\''),
(241040, 0, 1, 0, 0, 100, 9000, 12000, 19000, 25000, 11, 1251754, 4096, 0, 0, 1, 0, 0, 0, 0, 0, 0, 'Netherbreaker - In Combat - Cast \'Void Crash\''),
(241041, 0, 0, 0, 0, 100, 3000, 6000, 18000, 24000, 11, 1246945, 4096, 0, 0, 1, 0, 0, 0, 0, 0, 0, 'Manaforge Netherrider - In Combat - Cast \'Arm Arcano Emitter\''),
(248697, 0, 0, 1, 54, 100, 0, 0, 0, 0, 8, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 'Arcano Emitter - On Just Summoned - Set React State Passive'),
(248697, 0, 1, 2, 61, 100, 0, 0, 0, 0, 103, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 'Arcano Emitter - On link - Root'),
(248697, 0, 2, 0, 61, 100, 0, 0, 0, 0, 11, 1246947, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 'Arcano Emitter - On link - Cast \'Arcano Surge\''),
(248697, 0, 3, 0, 83, 100, 1246947, 0, 0, 0, 41, 500, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 'Arcano Emitter - On Spell \'Arcano Surge\' - Despawn'),
(521829, 1, 0, 0, 64, 100, 1, 0, 0, 0, 80, 52182900, 2, 0, 0, 1, 0, 0, 0, 0, 0, 0, 'Ethereal Console - On used - Play the message'),
(523393, 1, 0, 0, 64, 100, 1, 0, 0, 0, 80, 52339300, 2, 0, 0, 1, 0, 0, 0, 0, 0, 0, 'Ethereal Console - On used - Play the message'),
(523395, 1, 0, 0, 64, 100, 1, 0, 0, 0, 80, 52339500, 2, 0, 0, 1, 0, 0, 0, 0, 0, 0, 'Ethereal Console - On used - Play the message'),
(529752, 1, 0, 0, 64, 100, 1, 0, 0, 0, 12, 235388, 4, 120000, 3, 8, 0, 0, 366.9, 1294.5, -343.44, 4.9, 'Ethereal Console - On used - Summon the Tempest Keeper'),
(23538900, 9, 0, 0, 0, 100, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 'Alleria Windrunner - Alleria speaks'),
(23538900, 9, 1, 0, 0, 100, 5500, 5500, 0, 0, 1, 0, 0, 0, 0, 19, 235393, 30, 0, 0, 0, 0, 'Alleria Windrunner - Arator answers'),
(23571700, 9, 0, 0, 0, 100, 0, 0, 0, 0, 1, 0, 0, 0, 0, 19, 235714, 30, 0, 0, 0, 0, 'Alleria Windrunner - Arator speaks'),
(23571700, 9, 1, 0, 0, 100, 4000, 4000, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 'Alleria Windrunner - Alleria answers'),
(23571701, 9, 0, 0, 0, 100, 1000, 1000, 0, 0, 12, 242620, 3, 18000, 0, 1, 0, 0, 3, 0, 0, 0, 'Alleria Windrunner - Summon the Echo-Missive of Salhadaar'),
(23571701, 9, 1, 0, 0, 100, 1000, 1000, 0, 0, 1, 3, 0, 0, 0, 19, 242620, 15, 0, 0, 0, 0, 'Alleria Windrunner - The Echo-Missive speaks'),
(23571701, 9, 2, 0, 0, 100, 9000, 9000, 0, 0, 1, 0, 0, 0, 0, 19, 235713, 40, 0, 0, 0, 0, 'Alleria Windrunner - Lothraxion answers'),
(52182900, 9, 0, 0, 0, 100, 0, 0, 0, 0, 12, 242620, 3, 24000, 0, 1, 0, 0, 2.5, 2, 0, 0, 'Ethereal Console - Summon the Echo-Missive of Salhadaar'),
(52182900, 9, 1, 0, 0, 100, 0, 0, 0, 0, 12, 242619, 3, 24000, 0, 1, 0, 0, 2.5, -2, 0, 0, 'Ethereal Console - Summon the Echo-Missive of Xal\'atath'),
(52182900, 9, 2, 0, 0, 100, 1000, 1000, 0, 0, 1, 0, 0, 0, 0, 19, 242620, 15, 0, 0, 0, 0, 'Ethereal Console - Salhadaar speaks'),
(52182900, 9, 3, 0, 0, 100, 9000, 9000, 0, 0, 1, 0, 0, 0, 0, 19, 242619, 15, 0, 0, 0, 0, 'Ethereal Console - Xal\'atath answers'),
(52339300, 9, 0, 0, 0, 100, 0, 0, 0, 0, 12, 242620, 3, 24000, 0, 1, 0, 0, 2.5, 2, 0, 0, 'Ethereal Console - Summon the Echo-Missive of Salhadaar'),
(52339300, 9, 1, 0, 0, 100, 0, 0, 0, 0, 12, 242619, 3, 24000, 0, 1, 0, 0, 2.5, -2, 0, 0, 'Ethereal Console - Summon the Echo-Missive of Xal\'atath'),
(52339300, 9, 2, 0, 0, 100, 1000, 1000, 0, 0, 1, 1, 0, 0, 0, 19, 242620, 15, 0, 0, 0, 0, 'Ethereal Console - Salhadaar speaks'),
(52339300, 9, 3, 0, 0, 100, 9000, 9000, 0, 0, 1, 1, 0, 0, 0, 19, 242619, 15, 0, 0, 0, 0, 'Ethereal Console - Xal\'atath answers'),
(52339500, 9, 0, 0, 0, 100, 0, 0, 0, 0, 12, 242620, 3, 24000, 0, 1, 0, 0, 2.5, 2, 0, 0, 'Ethereal Console - Summon the Echo-Missive of Salhadaar'),
(52339500, 9, 1, 0, 0, 100, 0, 0, 0, 0, 12, 242619, 3, 24000, 0, 1, 0, 0, 2.5, -2, 0, 0, 'Ethereal Console - Summon the Echo-Missive of Xal\'atath'),
(52339500, 9, 2, 0, 0, 100, 1000, 1000, 0, 0, 1, 2, 0, 0, 0, 19, 242620, 15, 0, 0, 0, 0, 'Ethereal Console - Salhadaar speaks'),
(52339500, 9, 3, 0, 0, 100, 9000, 9000, 0, 0, 1, 2, 0, 0, 0, 19, 242619, 15, 0, 0, 0, 0, 'Ethereal Console - Xal\'atath answers');
