-- Harandar: what credits the objectives of What Doesn't Kill Them (90619), Echo of the Hunt (90094), Echo of the Call (90095), Culling the Spread
-- (86942), Weeding Out the Unwanted (91360), Tell the People What You Have Seen (86890) and Survive (86892).
-- Places: quest_poi_points and the guides' points; heights from the navmesh and the floors. Gossip options: the guides' ids and texts.
-- 90619: a bout ends at a quarter of the teammate's health. 90094, 90095: the visionstone's script credits the click by the spawn's StringId; the
-- stone's own creature beside it takes a talk.
-- 86892: two Lightblanched Ancients stand behind Rommath, and his ritual calls one more for the player who asks for it.
-- Estimates: the number and places of the weeds, every health and damage value, the reach of the come-near credits and every respawn time.

UPDATE `creature_template_difficulty` SET `ContentTuningID`=3321, `HealthModifier`=1.5, `DamageModifier`=0.7 WHERE `Entry` IN (246208, 246210, 246211);
UPDATE `creature_template` SET `faction`=190 WHERE `entry`=246208;
UPDATE `creature_template` SET `npcflag`=3 WHERE `entry`=246208;
UPDATE `creature_template` SET `npcflag`=1 WHERE `entry`=246211;
UPDATE `creature_template` SET `npcflag`=1 WHERE `entry`=246210;
UPDATE `creature_template` SET `npcflag`=1 WHERE `entry`=243306;
UPDATE `creature_template` SET `npcflag`=1 WHERE `entry`=243307;
UPDATE `creature_template` SET `faction`=14 WHERE `entry` IN (240388);
UPDATE `creature_template_difficulty` SET `ContentTuningID`=3321, `HealthModifier`=2, `DamageModifier`=1 WHERE `Entry` IN (240388);
UPDATE `creature_template` SET `npcflag`=1 WHERE `entry`=246710;
UPDATE `creature_template` SET `unit_flags`=33554944, `flags_extra`=128 WHERE `entry`=250361;
UPDATE `creature_template` SET `npcflag`=1 WHERE `entry`=240532;
UPDATE `creature_template` SET `faction`=14 WHERE `entry` IN (240570);
UPDATE `creature_template_difficulty` SET `ContentTuningID`=3085, `HealthModifier`=1.5, `DamageModifier`=0.6 WHERE `Entry` IN (240570);
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (240532, 243306, 243307, 246208, 246210, 246211, 246710, 250361);

DELETE FROM `creature` WHERE `guid` BETWEEN 99997600 AND 99997799;
INSERT INTO `creature` (`guid`, `id`, `map`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99997600, 246211, 2694, 0, -629.9, -1878.6, 941.06, 3, 15, 0, 0),
(99997601, 246210, 2694, 0, -635.4, -1866.5, 940.6, 4, 15, 0, 0),
(99997602, 243306, 2694, 0, 299.2, 837.8, 1165.85, 0, 60, 0, 0),
(99997603, 243307, 2694, 0, 372.40000000000003, 940.8, 1177.52, 0, 60, 0, 0),
(99997604, 240388, 2694, 0, 1232.3, 784.8, 1330.39, 1.6, 30, 0, 0),
(99997605, 246710, 2694, 0, 1031, -1027, 1075.22, 0.0, 20, 0, 0),
(99997606, 246710, 2694, 0, 1020, -1040, 1075.04, 1.1, 20, 0, 0),
(99997607, 246710, 2694, 0, 1040, -1010, 1074.67, 2.2, 20, 0, 0),
(99997608, 246710, 2694, 0, 1051.7, -1072.1, 1067.3, 3.3, 20, 0, 0),
(99997609, 246710, 2694, 0, 1070, -1060, 1067.13, 4.4, 20, 0, 0),
(99997610, 246710, 2694, 0, 1035, -1080, 1067.74, 5.5, 20, 0, 0),
(99997611, 246710, 2694, 0, 1055, -1090, 1070.17, 0.32, 20, 0, 0),
(99997612, 246710, 2694, 0, 1075, -1085, 1069.38, 1.42, 20, 0, 0),
(99997613, 246710, 2694, 0, 1065, -1110, 1070.11, 2.52, 20, 0, 0),
(99997614, 246710, 2694, 0, 1040, -1105, 1069.39, 3.62, 20, 0, 0),
(99997615, 246710, 2694, 0, 1045, -1066, 1067.5, 4.72, 20, 0, 0),
(99997616, 246710, 2694, 0, 1027, -1033, 1075.2, 5.82, 20, 0, 0),
(99997617, 246710, 2694, 0, 1036, -1021, 1075, 0.64, 20, 0, 0),
(99997618, 246710, 2694, 0, 1060, -1078, 1068.5, 1.74, 20, 0, 0),
(99997619, 250361, 2694, 0, -205.4, -214.9, 1002.76, 0, 60, 0, 0),
(99997620, 240532, 0, 0, 6580.4, -5375.1, 173.51, 4.2, 60, 0, 0),
(99997621, 240570, 0, 0, 6568, -5398, 173.48, 1.4, 30, 0, 0),
(99997622, 240570, 0, 0, 6587, -5398, 173.48, 1.4, 30, 0, 0);

DELETE FROM `gameobject` WHERE `guid` BETWEEN 99944100 AND 99944149;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `StringId`) VALUES
(99944100, 542334, 2694, 298.4, 837, 1165.85, 0, 0, 1, 120, 255, 1, 'go_harandar_visionstone', 'VisionstoneSecondTrial'),
(99944101, 542334, 2694, 371.6, 940, 1177.52, 0, 0, 1, 120, 255, 1, 'go_harandar_visionstone', 'VisionstoneThirdTrial');

DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (246208, 246211, 246210, 240532);
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`, `VerifiedBuild`) VALUES
(246208, 10246208, 0),
(246211, 10246211, 0),
(246210, 10246210, 0),
(240532, 10240532, 0);

DELETE FROM `gossip_menu` WHERE `MenuID` IN (10246208, 10246211, 10246210, 10240532);
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES
(10246208, 16777215, 0),
(10246211, 16777215, 0),
(10246210, 16777215, 0),
(10240532, 16777215, 0);

DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (10246208, 10246211, 10246210, 10240532);
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`, `Flags`, `ActionMenuID`) VALUES
(10246208, 135664, 0, '<Ask your new teammate to spar.>', 1, 0),
(10246211, 135666, 0, '<Ask your new teammate to spar.>', 1, 0),
(10246210, 135663, 0, '<Ask your new teammate to spar.>', 1, 0),
(10240532, 132750, 0, 'Begin the ritual.', 1, 0);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (246208, 246211, 246210, 243306, 243307, 246710, 250361, 240532);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(246208, 0, 0, 1, 62, 0, 10246208, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Brakko - Option selected - Close Gossip'),
(246208, 0, 1, 2, 61, 0, 0, 0, 0, 0, 0, 83, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Brakko - Option selected - No gossip in the fight'),
(246208, 0, 2, 3, 61, 0, 0, 0, 0, 0, 0, 2, 14, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Brakko - Option selected - Turn hostile'),
(246208, 0, 3, 0, 61, 0, 0, 0, 0, 0, 0, 49, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Brakko - Option selected - Attack the player'),
(246208, 0, 4, 5, 25, 0, 0, 0, 0, 0, 0, 2, 190, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Brakko - On reset - Friendly'),
(246208, 0, 5, 0, 61, 0, 0, 0, 0, 0, 0, 81, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Brakko - On reset - Gossip'),
(246208, 0, 6, 7, 2, 1, 0, 25, 0, 0, 0, 33, 246208, 0, 0, 0, 0, 0, 27, 0, 0, 0, 0, 0, 'Brakko - Under 25% health - Quest Credit'),
(246208, 0, 7, 0, 61, 0, 0, 0, 0, 0, 0, 41, 100, 15, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Brakko - Under 25% health - The bout is over'),
(246211, 0, 0, 1, 62, 0, 10246211, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Ziny - Option selected - Close Gossip'),
(246211, 0, 1, 2, 61, 0, 0, 0, 0, 0, 0, 83, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Ziny - Option selected - No gossip in the fight'),
(246211, 0, 2, 3, 61, 0, 0, 0, 0, 0, 0, 2, 14, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Ziny - Option selected - Turn hostile'),
(246211, 0, 3, 0, 61, 0, 0, 0, 0, 0, 0, 49, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Ziny - Option selected - Attack the player'),
(246211, 0, 4, 5, 25, 0, 0, 0, 0, 0, 0, 2, 35, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Ziny - On reset - Friendly'),
(246211, 0, 5, 0, 61, 0, 0, 0, 0, 0, 0, 81, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Ziny - On reset - Gossip'),
(246211, 0, 6, 7, 2, 1, 0, 25, 0, 0, 0, 33, 246211, 0, 0, 0, 0, 0, 27, 0, 0, 0, 0, 0, 'Ziny - Under 25% health - Quest Credit'),
(246211, 0, 7, 0, 61, 0, 0, 0, 0, 0, 0, 41, 100, 15, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Ziny - Under 25% health - The bout is over'),
(246210, 0, 0, 1, 62, 0, 10246210, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Tuktuk - Option selected - Close Gossip'),
(246210, 0, 1, 2, 61, 0, 0, 0, 0, 0, 0, 83, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Tuktuk - Option selected - No gossip in the fight'),
(246210, 0, 2, 3, 61, 0, 0, 0, 0, 0, 0, 2, 14, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Tuktuk - Option selected - Turn hostile'),
(246210, 0, 3, 0, 61, 0, 0, 0, 0, 0, 0, 49, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Tuktuk - Option selected - Attack the player'),
(246210, 0, 4, 5, 25, 0, 0, 0, 0, 0, 0, 2, 35, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Tuktuk - On reset - Friendly'),
(246210, 0, 5, 0, 61, 0, 0, 0, 0, 0, 0, 81, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Tuktuk - On reset - Gossip'),
(246210, 0, 6, 7, 2, 1, 0, 25, 0, 0, 0, 33, 246210, 0, 0, 0, 0, 0, 27, 0, 0, 0, 0, 0, 'Tuktuk - Under 25% health - Quest Credit'),
(246210, 0, 7, 0, 61, 0, 0, 0, 0, 0, 0, 41, 100, 15, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Tuktuk - Under 25% health - The bout is over'),
(243306, 0, 0, 1, 64, 0, 0, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Ancient Visionstone - Clicked - Close Gossip'),
(243306, 0, 1, 0, 61, 0, 0, 0, 0, 0, 0, 153, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Ancient Visionstone - Clicked - Talk Credit'),
(243307, 0, 0, 1, 64, 0, 0, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Ancient Visionstone - Clicked - Close Gossip'),
(243307, 0, 1, 0, 61, 0, 0, 0, 0, 0, 0, 153, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Ancient Visionstone - Clicked - Talk Credit'),
(246710, 0, 0, 1, 64, 0, 0, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Allergenic Weed - Clicked - Close Gossip'),
(246710, 0, 1, 2, 61, 0, 0, 0, 0, 0, 0, 33, 246710, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Allergenic Weed - Clicked - Quest Credit'),
(246710, 0, 2, 0, 61, 0, 0, 0, 0, 0, 0, 41, 500, 20, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Allergenic Weed - Clicked - Despawn'),
(250361, 0, 0, 0, 60, 0, 0, 1000, 1000, 1000, 1000, 33, 250361, 0, 0, 0, 0, 0, 18, 15, 0, 0, 0, 0, 'The Den - Every 1 s, players within 15 yd - Quest Credit'),
(240532, 0, 0, 1, 62, 0, 10240532, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Grand Magister Rommath - Option selected - Close Gossip'),
(240532, 0, 1, 2, 61, 0, 0, 0, 0, 0, 0, 33, 240535, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Grand Magister Rommath - Option selected - Quest Credit'),
(240532, 0, 2, 0, 61, 0, 0, 0, 0, 0, 0, 12, 240570, 1, 60000, 0, 7, 1, 8, 0, 6577.2, -5389.2, 173.67, 1.4, 'Grand Magister Rommath - Option selected - An ancient comes for the player');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=10246208 AND `SourceId`=0 AND `SourceEntry` IN (0);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=10246211 AND `SourceId`=0 AND `SourceEntry` IN (0);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=10246210 AND `SourceId`=0 AND `SourceEntry` IN (0);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceId`=0 AND `SourceEntry` IN (243306, 243307, 246710);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=10240532 AND `SourceId`=0 AND `SourceEntry` IN (0);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(15, 10246208, 0, 0, 0, 47, 0, 90619, 8, 0, 0, 'Brakko - option 0 while the quest needs it'),
(15, 10246208, 0, 0, 0, 48, 0, 462333, 0, 0, 0, 'Brakko - option 0 while the quest needs it'),
(15, 10246211, 0, 0, 0, 47, 0, 90619, 8, 0, 0, 'Ziny - option 0 while the quest needs it'),
(15, 10246211, 0, 0, 0, 48, 0, 462335, 0, 0, 0, 'Ziny - option 0 while the quest needs it'),
(15, 10246210, 0, 0, 0, 47, 0, 90619, 8, 0, 0, 'Tuktuk - option 0 while the quest needs it'),
(15, 10246210, 0, 0, 0, 48, 0, 462336, 0, 0, 0, 'Tuktuk - option 0 while the quest needs it'),
(22, 1, 243306, 0, 0, 47, 0, 90094, 8, 0, 0, 'Ancient Visionstone - while the quest needs it'),
(22, 1, 243306, 0, 0, 48, 0, 460698, 0, 0, 0, 'Ancient Visionstone - while the quest needs it'),
(22, 1, 243307, 0, 0, 47, 0, 90095, 8, 0, 0, 'Ancient Visionstone - while the quest needs it'),
(22, 1, 243307, 0, 0, 48, 0, 460701, 0, 0, 0, 'Ancient Visionstone - while the quest needs it'),
(22, 1, 246710, 0, 0, 47, 0, 91360, 8, 0, 0, 'Allergenic Weed - while the quest needs it'),
(15, 10240532, 0, 0, 0, 47, 0, 86892, 8, 0, 0, 'Grand Magister Rommath - option 0 while the quest needs it'),
(15, 10240532, 0, 0, 0, 48, 0, 459482, 0, 0, 0, 'Grand Magister Rommath - option 0 while the quest needs it');
