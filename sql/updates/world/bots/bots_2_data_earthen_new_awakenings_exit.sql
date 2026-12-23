-- Earthen 'New Awakenings' exit chain on map 2739 (Hall of Awakening) with functional data:
-- 79202 "Rock Beats Rock" -> 79203 "Authorization: Negated" -> 79204 "Whoever You Want to Be"
-- -> 81886 "For the Alliance" (race 85) / 81888 "For the Horde" (race 84) -> the faction portal
-- -> 81887 / 81889 "Stranger in a Strange Land" at the capital.
-- Not retail-accurate: positions are the Zygor guide points (Earthen Starter (10-11), steps 10-25), z read on the
-- slice (navmesh/vmap at each point). Upstream spawns on 2739 (2026_10_26_01_world.sql, 2026_10_29_00_world.sql) cover
-- quest 79200 only; nothing below duplicates them.
-- creature guids 99275090..99275105, gameobject guids 70708115..70708116 (above the DB's max guids).

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=5 AND `SourceEntry`=227273;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=10275 AND `SourceEntry`=0 AND `SourceId`=0 AND `ElseGroup`=1 AND `ConditionTypeOrReference`=16 AND `ConditionTarget`=0 AND `ConditionValue1`=262144 AND `ConditionValue2`=0 AND `ConditionValue3`=0 AND `ConditionStringValue1`='';
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(22, 5, 227273, 0, 0, 38, 1, 30, 4, 0, '', 'Awakened Machinist damaged - its health is 30% or less'),
(26, 10275, 0, 0, 1, 16, 0, 262144, 0, 0, '', 'Player is race Earthen (Alliance)');

DELETE FROM `creature` WHERE `guid` IN (99275090, 99275091, 99275092, 99275093, 99275094, 99275095, 99275096, 99275097, 99275098, 99275099, 99275100, 99275102, 99275103);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `npcflag`) VALUES
(99275090, 227273, 2739, 0, 0, 1436.77, 144.052, 24.6, 3.1, 30, 1),
(99275091, 227273, 2739, 0, 0, 1424.77, 144.052, 24.6, 0, 30, 1),
(99275092, 227273, 2739, 0, 0, 1430.77, 150.052, 24.6, 4.7, 30, 1),
(99275093, 227273, 2739, 0, 0, 1430.77, 138.052, 24.6, 1.6, 30, 1),
(99275094, 227273, 2739, 0, 0, 1435, 148.3, 24.6, 3.9, 30, 1),
(99275095, 227273, 2739, 0, 0, 1426.5, 139.8, 24.6, 0.8, 30, 1),
(99275096, 221889, 2739, 0, 0, 1440.56, 257.686, 46, 4.7, 120, 3),
(99275097, 221898, 2739, 0, 0, 1438.44, 256.358, 46, 4.7, 120, 3),
(99275098, 221917, 2739, 0, 0, 1432.6, 304.059, 46, 4.7, 30, NULL),
(99275099, 221917, 2739, 0, 0, 1437.6, 306.059, 46, 4.7, 30, NULL),
(99275100, 221900, 2739, 0, 0, 1441.27, 385.922, 57, 4.7, 120, 3),
(99275102, 224806, 0, 1519, 9171, -8200.63, 746.268, 76.7, 4.7, 120, 2),
(99275103, 133407, 1, 1637, 0, 1564.1, -4191.49, 53.7, 4.7, 120, NULL);

DELETE FROM `creature_questender` WHERE `id` IN (221889, 221890, 221900, 224806, 224807);
DELETE FROM `creature_questender` WHERE (`id`, `quest`) IN ((133362, 81886), (133407, 81888));
INSERT INTO `creature_questender` (`id`, `quest`) VALUES
(133362, 81886),
(133407, 81888),
(221889, 79202),
(221890, 79204),
(221900, 79203),
(224806, 81887),
(224807, 81889);

DELETE FROM `creature_queststarter` WHERE `id` IN (221888, 221890, 221898, 221900);
DELETE FROM `creature_queststarter` WHERE (`id`, `quest`) IN ((133362, 81887), (133407, 81889));
INSERT INTO `creature_queststarter` (`id`, `quest`) VALUES
(133362, 81887),
(133407, 81889),
(221888, 79202),
(221890, 81886),
(221890, 81888),
(221898, 79203),
(221900, 79204);

UPDATE `creature_template` SET `faction`=14 WHERE `entry`=221917;

DELETE FROM `creature_template_difficulty` WHERE `Entry` IN (221917, 227273);
INSERT INTO `creature_template_difficulty` (`Entry`, `DifficultyID`, `ContentTuningID`, `HealthScalingExpansion`, `HealthModifier`, `CreatureDifficultyID`, `TypeFlags`) VALUES
(221917, 0, 863, 0, 4, 271732, 2147483712),
(227273, 0, 863, 11, 2, 278440, 0);

DELETE FROM `creature_template_gossip` WHERE `CreatureID`=227273;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(227273, 90530);

DELETE FROM `gameobject` WHERE `guid` IN (70708115, 70708116);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(70708115, 442743, 2739, 1451.77, 465.749, 59.6, 4.7, -0.7109, 0.7033, 120, 255, 1),
(70708116, 442744, 2739, 1413.72, 466.988, 59.6, 4.7, -0.7109, 0.7033, 120, 255, 1);

DELETE FROM `gossip_menu` WHERE `MenuID`=90530;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(90530, 68);

DELETE FROM `gossip_menu_option` WHERE `MenuID`=90530;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`) VALUES
(90530, 122263, 0, 'Let\'s spar!');

DELETE FROM `quest_template_addon` WHERE `ID` IN (79202, 79203, 79204, 81886, 81887, 81888, 81889);
INSERT INTO `quest_template_addon` (`ID`, `PrevQuestID`) VALUES
(79202, 79200),
(79203, 79202),
(79204, 79203),
(81886, 79204),
(81887, 81886),
(81888, 79204),
(81889, 81888);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (221890, 221898, 227273);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(221890, 0, 0, 0, 10, 2, 16, 1000, 1000, 33, 223288, 0, 7, 'Dawn - Out of combat LOS - credit 223288 to the invoker (79204)'),
(221898, 0, 0, 0, 10, 2, 16, 1000, 1000, 33, 223284, 0, 7, 'Speaker Kuldas - Out of combat LOS - credit 223284 to the invoker (79203)'),
(227273, 0, 0, 1, 62, 90530, 0, 0, 0, 72, 0, 0, 7, 'Awakened Machinist - On gossip option 0 selected - close gossip'),
(227273, 0, 1, 2, 61, 0, 0, 0, 0, 2, 14, 0, 1, 'Awakened Machinist - Linked - set faction hostile'),
(227273, 0, 2, 3, 61, 0, 0, 0, 0, 42, 0, 10, 1, 'Awakened Machinist - Linked - cannot drop below 10% health'),
(227273, 0, 3, 0, 61, 0, 0, 0, 0, 49, 0, 0, 7, 'Awakened Machinist - Linked - attack the invoker'),
(227273, 0, 4, 5, 32, 0, 999999999, 0, 0, 33, 222871, 0, 7, 'Awakened Machinist - On damaged at 30% health or less - credit 222871 to the attacker (79202)'),
(227273, 0, 5, 6, 61, 0, 0, 0, 0, 2, 0, 0, 1, 'Awakened Machinist - Linked - restore the template faction (friendly)'),
(227273, 0, 6, 0, 61, 0, 0, 0, 0, 24, 0, 0, 1, 'Awakened Machinist - Linked - evade (reset)');

DELETE FROM `spell_target_position` WHERE `ID` IN (453339, 453340);
INSERT INTO `spell_target_position` (`ID`, `EffectIndex`, `OrderIndex`, `MapID`, `PositionX`, `PositionY`, `PositionZ`, `Orientation`) VALUES
(453339, 0, 0, 1, 1557.15, -4216.37, 54.1, 3.0082),
(453340, 0, 0, 0, -8196.3, 745.3, 78.4, 1.9502);
