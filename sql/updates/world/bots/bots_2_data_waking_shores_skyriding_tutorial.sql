-- The skyriding lessons at the Ruby Lifeshrine (65118, 65120, 65133, 77345), the race to the Skytop Observatory (68796),
-- the Rostrum of Transformation (68797) and Relastrasza's ride (68799):
-- * The rings of a lesson (kill credit 182800) and its target area (182847) are areatriggers. Ring n credits only when
--   n-1 rings have been credited, so a lesson is one course flown in order; the target area credits once its rings
--   are done. Spell 361507 and 361578 play sound 195100 with their credits: so do the triggers.
-- * Each lesson shows its rings, and only to who has the lesson in progress: a generic object with the client's Soar Ring
--   model (display 75659, 23 yd across), one object entry per lesson.
-- * The horizontal ring positions are the RestedXP guide's waypoints of each lesson. Ring 5 of 65120, all heights and
--   the ring model are a reconstruction: on the live servers the rings are creatures summoned for the player, and no
--   capture has them. The target area is the pillar top Celormu stands on.
-- * The race's finish credits 198050 at the end point of the quest's own map blob on the Skytop terrace. The start
--   credit 198049 is sequenced before it, so arriving without starting the race credits nothing.
-- * The rostrum objects 376883, 382115 and 377584 stand where a capture has them; using 376883 opens its customization
--   window and gives the credit 193369 of Kill Credit: Rostrum 393376. The client's spells 393377 and 393378 "Checking If
--   Player is on Rostrum" test each second for a player standing on it, so stepping on it credits too.
-- * Relastrasza 199684 is spell-clicked with 397361, whose own effect gives the credit 199685. The flight itself is
--   not in the client data (no taxi path leaves her), so the click only credits.

DELETE FROM `areatrigger_template` WHERE `IsCustom`=1 AND `Id` IN (99876100, 99876101, 99876102, 99876103, 99876104, 99876105, 99876106, 99876107, 99876108, 99876109, 99876110, 99876111, 99876112, 99876113, 99876114, 99876115, 99876116, 99876117, 99876118, 99876119, 99876120, 99876121, 99876122, 99876123, 99876124, 99876149);
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`) VALUES
(99876100, 1),
(99876101, 1),
(99876102, 1),
(99876103, 1),
(99876104, 1),
(99876105, 1),
(99876106, 1),
(99876107, 1),
(99876108, 1),
(99876109, 1),
(99876110, 1),
(99876111, 1),
(99876112, 1),
(99876113, 1),
(99876114, 1),
(99876115, 1),
(99876116, 1),
(99876117, 1),
(99876118, 1),
(99876119, 1),
(99876120, 1),
(99876121, 1),
(99876122, 1),
(99876123, 1),
(99876124, 1),
(99876149, 1);

DELETE FROM `areatrigger_create_properties` WHERE `IsCustom`=1 AND `Id` IN (99876100, 99876101, 99876102, 99876103, 99876104, 99876105, 99876106, 99876107, 99876108, 99876109, 99876110, 99876111, 99876112, 99876113, 99876114, 99876115, 99876116, 99876117, 99876118, 99876119, 99876120, 99876121, 99876122, 99876123, 99876124, 99876149);
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Shape`, `ShapeData0`, `ShapeData1`) VALUES
(99876100, 1, 99876100, 1, 0, 12, 12),
(99876101, 1, 99876101, 1, 0, 12, 12),
(99876102, 1, 99876102, 1, 0, 12, 12),
(99876103, 1, 99876103, 1, 0, 12, 12),
(99876104, 1, 99876104, 1, 0, 12, 12),
(99876105, 1, 99876105, 1, 0, 12, 12),
(99876106, 1, 99876106, 1, 0, 12, 12),
(99876107, 1, 99876107, 1, 0, 12, 12),
(99876108, 1, 99876108, 1, 0, 12, 12),
(99876109, 1, 99876109, 1, 0, 12, 12),
(99876110, 1, 99876110, 1, 0, 12, 12),
(99876111, 1, 99876111, 1, 0, 12, 12),
(99876112, 1, 99876112, 1, 0, 12, 12),
(99876113, 1, 99876113, 1, 0, 12, 12),
(99876114, 1, 99876114, 1, 0, 12, 12),
(99876115, 1, 99876115, 1, 0, 12, 12),
(99876116, 1, 99876116, 1, 0, 12, 12),
(99876117, 1, 99876117, 1, 0, 12, 12),
(99876118, 1, 99876118, 1, 0, 12, 12),
(99876119, 1, 99876119, 1, 0, 12, 12),
(99876120, 1, 99876120, 1, 0, 12, 12),
(99876121, 1, 99876121, 1, 0, 12, 12),
(99876122, 1, 99876122, 1, 0, 12, 12),
(99876123, 1, 99876123, 1, 0, 12, 12),
(99876124, 1, 99876124, 1, 0, 25, 25),
(99876149, 1, 99876149, 1, 0, 5, 5);

DELETE FROM `areatrigger` WHERE `SpawnId` IN (99876100, 99876101, 99876102, 99876103, 99876104, 99876105, 99876106, 99876107, 99876108, 99876109, 99876110, 99876111, 99876112, 99876113, 99876114, 99876115, 99876116, 99876117, 99876118, 99876119, 99876120, 99876121, 99876122, 99876123, 99876124, 99876149);
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `SpawnDifficulties`, `PosX`, `PosY`, `PosZ`, `Orientation`, `ScriptName`, `Comment`) VALUES
(99876100, 99876100, 1, 2444, '0', 1917.6, 56, 270, 0, 'SmartAreaTriggerAI', 'Skyriding lesson 65118: ring 1'),
(99876101, 99876101, 1, 2444, '0', 1967.6, 59, 250, 0, 'SmartAreaTriggerAI', 'Skyriding lesson 65118: ring 2'),
(99876102, 99876102, 1, 2444, '0', 2029.3, 63, 225, 0, 'SmartAreaTriggerAI', 'Skyriding lesson 65118: ring 3'),
(99876103, 99876103, 1, 2444, '0', 2086.8, 67, 201, 0, 'SmartAreaTriggerAI', 'Skyriding lesson 65118: ring 4'),
(99876104, 99876104, 1, 2444, '0', 2156.5, 69, 172, 0, 'SmartAreaTriggerAI', 'Skyriding lesson 65118: ring 5'),
(99876105, 99876105, 1, 2444, '0', 1843.6, 54, 290, 0, 'SmartAreaTriggerAI', 'Skyriding lesson 65120: ring 1'),
(99876106, 99876106, 1, 2444, '0', 1878, 54, 255, 0, 'SmartAreaTriggerAI', 'Skyriding lesson 65120: ring 2'),
(99876107, 99876107, 1, 2444, '0', 1959, 58, 198, 0, 'SmartAreaTriggerAI', 'Skyriding lesson 65120: ring 3'),
(99876108, 99876108, 1, 2444, '0', 2065, 63, 172, 0, 'SmartAreaTriggerAI', 'Skyriding lesson 65120: ring 4'),
(99876109, 99876109, 1, 2444, '0', 2150, 67, 160, 0, 'SmartAreaTriggerAI', 'Skyriding lesson 65120: ring 5'),
(99876110, 99876110, 1, 2444, '0', 1843.6, 54, 290, 0, 'SmartAreaTriggerAI', 'Skyriding lesson 65133: ring 1'),
(99876111, 99876111, 1, 2444, '0', 1862, 54, 262, 0, 'SmartAreaTriggerAI', 'Skyriding lesson 65133: ring 2'),
(99876112, 99876112, 1, 2444, '0', 1905, 56, 205, 0, 'SmartAreaTriggerAI', 'Skyriding lesson 65133: ring 3'),
(99876113, 99876113, 1, 2444, '0', 2021, 62, 128, 0, 'SmartAreaTriggerAI', 'Skyriding lesson 65133: ring 4'),
(99876114, 99876114, 1, 2444, '0', 2140, 68, 122, 0, 'SmartAreaTriggerAI', 'Skyriding lesson 65133: ring 5'),
(99876115, 99876115, 1, 2444, '0', 1994.7, 45.5, 235, 0, 'SmartAreaTriggerAI', 'Skyriding lesson 77345: ring 1'),
(99876116, 99876116, 1, 2444, '0', 2165.5, 55, 215, 0, 'SmartAreaTriggerAI', 'Skyriding lesson 77345: ring 2'),
(99876117, 99876117, 1, 2444, '0', 2357, 178.8, 200, 0, 'SmartAreaTriggerAI', 'Skyriding lesson 77345: ring 3'),
(99876118, 99876118, 1, 2444, '0', 2345, 408.6, 190, 0, 'SmartAreaTriggerAI', 'Skyriding lesson 77345: ring 4'),
(99876119, 99876119, 1, 2444, '0', 2161, 529, 185, 0, 'SmartAreaTriggerAI', 'Skyriding lesson 77345: ring 5'),
(99876120, 99876120, 1, 2444, '0', 1971, 472.5, 180, 0, 'SmartAreaTriggerAI', 'Skyriding lesson 77345: ring 6'),
(99876121, 99876121, 1, 2444, '0', 1917, 289, 175, 0, 'SmartAreaTriggerAI', 'Skyriding lesson 77345: ring 7'),
(99876122, 99876122, 1, 2444, '0', 2019.7, 127.7, 165, 0, 'SmartAreaTriggerAI', 'Skyriding lesson 77345: ring 8'),
(99876123, 99876123, 1, 2444, '0', 2228, 69, 143.2, 0, 'SmartAreaTriggerAI', 'Skyriding lessons: target area'),
(99876124, 99876124, 1, 2444, '0', 2414, -1174, 342, 0, 'SmartAreaTriggerAI', 'Skytop Observatory race 68796: finish'),
(99876149, 99876149, 1, 2444, '0', 2278.04, -1251.99, 349.5, 0, 'SmartAreaTriggerAI', 'Rostrum of Transformation (68797)');

DELETE FROM `smart_scripts` WHERE `source_type`=12 AND `entryorguid` IN (99876100, 99876101, 99876102, 99876103, 99876104, 99876105, 99876106, 99876107, 99876108, 99876109, 99876110, 99876111, 99876112, 99876113, 99876114, 99876115, 99876116, 99876117, 99876118, 99876119, 99876120, 99876121, 99876122, 99876123, 99876124, 99876149);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `target_type`, `target_param1`, `comment`) VALUES
(99876100, 12, 0, 1, 46, 0, 0, 33, 182800, 0, 0, 7, 0, 'Skyriding lesson 65118: ring 1'),
(99876100, 12, 1, 0, 61, 0, 0, 4, 195100, 1, 0, 7, 0, 'Skyriding lesson 65118: ring 1'),
(99876101, 12, 0, 1, 46, 0, 0, 33, 182800, 0, 0, 7, 0, 'Skyriding lesson 65118: ring 2'),
(99876101, 12, 1, 0, 61, 0, 0, 4, 195100, 1, 0, 7, 0, 'Skyriding lesson 65118: ring 2'),
(99876102, 12, 0, 1, 46, 0, 0, 33, 182800, 0, 0, 7, 0, 'Skyriding lesson 65118: ring 3'),
(99876102, 12, 1, 0, 61, 0, 0, 4, 195100, 1, 0, 7, 0, 'Skyriding lesson 65118: ring 3'),
(99876103, 12, 0, 1, 46, 0, 0, 33, 182800, 0, 0, 7, 0, 'Skyriding lesson 65118: ring 4'),
(99876103, 12, 1, 0, 61, 0, 0, 4, 195100, 1, 0, 7, 0, 'Skyriding lesson 65118: ring 4'),
(99876104, 12, 0, 1, 46, 0, 0, 33, 182800, 0, 0, 7, 0, 'Skyriding lesson 65118: ring 5'),
(99876104, 12, 1, 0, 61, 0, 0, 4, 195100, 1, 0, 7, 0, 'Skyriding lesson 65118: ring 5'),
(99876105, 12, 0, 1, 46, 0, 0, 33, 182800, 0, 0, 7, 0, 'Skyriding lesson 65120: ring 1'),
(99876105, 12, 1, 0, 61, 0, 0, 4, 195100, 1, 0, 7, 0, 'Skyriding lesson 65120: ring 1'),
(99876106, 12, 0, 1, 46, 0, 0, 33, 182800, 0, 0, 7, 0, 'Skyriding lesson 65120: ring 2'),
(99876106, 12, 1, 0, 61, 0, 0, 4, 195100, 1, 0, 7, 0, 'Skyriding lesson 65120: ring 2'),
(99876107, 12, 0, 1, 46, 0, 0, 33, 182800, 0, 0, 7, 0, 'Skyriding lesson 65120: ring 3'),
(99876107, 12, 1, 0, 61, 0, 0, 4, 195100, 1, 0, 7, 0, 'Skyriding lesson 65120: ring 3'),
(99876108, 12, 0, 1, 46, 0, 0, 33, 182800, 0, 0, 7, 0, 'Skyriding lesson 65120: ring 4'),
(99876108, 12, 1, 0, 61, 0, 0, 4, 195100, 1, 0, 7, 0, 'Skyriding lesson 65120: ring 4'),
(99876109, 12, 0, 1, 46, 0, 0, 33, 182800, 0, 0, 7, 0, 'Skyriding lesson 65120: ring 5'),
(99876109, 12, 1, 0, 61, 0, 0, 4, 195100, 1, 0, 7, 0, 'Skyriding lesson 65120: ring 5'),
(99876110, 12, 0, 1, 46, 0, 0, 33, 182800, 0, 0, 7, 0, 'Skyriding lesson 65133: ring 1'),
(99876110, 12, 1, 0, 61, 0, 0, 4, 195100, 1, 0, 7, 0, 'Skyriding lesson 65133: ring 1'),
(99876111, 12, 0, 1, 46, 0, 0, 33, 182800, 0, 0, 7, 0, 'Skyriding lesson 65133: ring 2'),
(99876111, 12, 1, 0, 61, 0, 0, 4, 195100, 1, 0, 7, 0, 'Skyriding lesson 65133: ring 2'),
(99876112, 12, 0, 1, 46, 0, 0, 33, 182800, 0, 0, 7, 0, 'Skyriding lesson 65133: ring 3'),
(99876112, 12, 1, 0, 61, 0, 0, 4, 195100, 1, 0, 7, 0, 'Skyriding lesson 65133: ring 3'),
(99876113, 12, 0, 1, 46, 0, 0, 33, 182800, 0, 0, 7, 0, 'Skyriding lesson 65133: ring 4'),
(99876113, 12, 1, 0, 61, 0, 0, 4, 195100, 1, 0, 7, 0, 'Skyriding lesson 65133: ring 4'),
(99876114, 12, 0, 1, 46, 0, 0, 33, 182800, 0, 0, 7, 0, 'Skyriding lesson 65133: ring 5'),
(99876114, 12, 1, 0, 61, 0, 0, 4, 195100, 1, 0, 7, 0, 'Skyriding lesson 65133: ring 5'),
(99876115, 12, 0, 1, 46, 0, 0, 33, 182800, 0, 0, 7, 0, 'Skyriding lesson 77345: ring 1'),
(99876115, 12, 1, 0, 61, 0, 0, 4, 195100, 1, 0, 7, 0, 'Skyriding lesson 77345: ring 1'),
(99876116, 12, 0, 1, 46, 0, 0, 33, 182800, 0, 0, 7, 0, 'Skyriding lesson 77345: ring 2'),
(99876116, 12, 1, 0, 61, 0, 0, 4, 195100, 1, 0, 7, 0, 'Skyriding lesson 77345: ring 2'),
(99876117, 12, 0, 1, 46, 0, 0, 33, 182800, 0, 0, 7, 0, 'Skyriding lesson 77345: ring 3'),
(99876117, 12, 1, 0, 61, 0, 0, 4, 195100, 1, 0, 7, 0, 'Skyriding lesson 77345: ring 3'),
(99876118, 12, 0, 1, 46, 0, 0, 33, 182800, 0, 0, 7, 0, 'Skyriding lesson 77345: ring 4'),
(99876118, 12, 1, 0, 61, 0, 0, 4, 195100, 1, 0, 7, 0, 'Skyriding lesson 77345: ring 4'),
(99876119, 12, 0, 1, 46, 0, 0, 33, 182800, 0, 0, 7, 0, 'Skyriding lesson 77345: ring 5'),
(99876119, 12, 1, 0, 61, 0, 0, 4, 195100, 1, 0, 7, 0, 'Skyriding lesson 77345: ring 5'),
(99876120, 12, 0, 1, 46, 0, 0, 33, 182800, 0, 0, 7, 0, 'Skyriding lesson 77345: ring 6'),
(99876120, 12, 1, 0, 61, 0, 0, 4, 195100, 1, 0, 7, 0, 'Skyriding lesson 77345: ring 6'),
(99876121, 12, 0, 1, 46, 0, 0, 33, 182800, 0, 0, 7, 0, 'Skyriding lesson 77345: ring 7'),
(99876121, 12, 1, 0, 61, 0, 0, 4, 195100, 1, 0, 7, 0, 'Skyriding lesson 77345: ring 7'),
(99876122, 12, 0, 1, 46, 0, 0, 33, 182800, 0, 0, 7, 0, 'Skyriding lesson 77345: ring 8'),
(99876122, 12, 1, 0, 61, 0, 0, 4, 195100, 1, 0, 7, 0, 'Skyriding lesson 77345: ring 8'),
(99876123, 12, 0, 1, 46, 0, 0, 33, 182847, 0, 0, 7, 0, 'Skyriding lessons: target area'),
(99876123, 12, 1, 0, 61, 0, 0, 4, 195100, 1, 0, 7, 0, 'Skyriding lessons: target area'),
(99876124, 12, 0, 0, 46, 0, 0, 33, 198050, 0, 0, 7, 0, 'Skytop Observatory race 68796: finish'),
(99876149, 12, 0, 0, 46, 0, 0, 33, 193369, 0, 0, 7, 0, 'Rostrum of Transformation (68797)');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceId`=12 AND `SourceEntry` IN (99876100, 99876101, 99876102, 99876103, 99876104, 99876105, 99876106, 99876107, 99876108, 99876109, 99876110, 99876111, 99876112, 99876113, 99876114, 99876115, 99876116, 99876117, 99876118, 99876119, 99876120, 99876121, 99876122, 99876123, 99876124, 99876149);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(22, 1, 99876100, 12, 0, 47, 0, 65118, 8, 0, '', 'quest 65118 incomplete'),
(22, 1, 99876100, 12, 0, 48, 0, 422163, 0, 0, '', '0 rings credited'),
(22, 1, 99876101, 12, 0, 47, 0, 65118, 8, 0, '', 'quest 65118 incomplete'),
(22, 1, 99876101, 12, 0, 48, 0, 422163, 0, 1, '', '1 rings credited'),
(22, 1, 99876102, 12, 0, 47, 0, 65118, 8, 0, '', 'quest 65118 incomplete'),
(22, 1, 99876102, 12, 0, 48, 0, 422163, 0, 2, '', '2 rings credited'),
(22, 1, 99876103, 12, 0, 47, 0, 65118, 8, 0, '', 'quest 65118 incomplete'),
(22, 1, 99876103, 12, 0, 48, 0, 422163, 0, 3, '', '3 rings credited'),
(22, 1, 99876104, 12, 0, 47, 0, 65118, 8, 0, '', 'quest 65118 incomplete'),
(22, 1, 99876104, 12, 0, 48, 0, 422163, 0, 4, '', '4 rings credited'),
(22, 1, 99876105, 12, 0, 47, 0, 65120, 8, 0, '', 'quest 65120 incomplete'),
(22, 1, 99876105, 12, 0, 48, 0, 422183, 0, 0, '', '0 rings credited'),
(22, 1, 99876106, 12, 0, 47, 0, 65120, 8, 0, '', 'quest 65120 incomplete'),
(22, 1, 99876106, 12, 0, 48, 0, 422183, 0, 1, '', '1 rings credited'),
(22, 1, 99876107, 12, 0, 47, 0, 65120, 8, 0, '', 'quest 65120 incomplete'),
(22, 1, 99876107, 12, 0, 48, 0, 422183, 0, 2, '', '2 rings credited'),
(22, 1, 99876108, 12, 0, 47, 0, 65120, 8, 0, '', 'quest 65120 incomplete'),
(22, 1, 99876108, 12, 0, 48, 0, 422183, 0, 3, '', '3 rings credited'),
(22, 1, 99876109, 12, 0, 47, 0, 65120, 8, 0, '', 'quest 65120 incomplete'),
(22, 1, 99876109, 12, 0, 48, 0, 422183, 0, 4, '', '4 rings credited'),
(22, 1, 99876110, 12, 0, 47, 0, 65133, 8, 0, '', 'quest 65133 incomplete'),
(22, 1, 99876110, 12, 0, 48, 0, 422212, 0, 0, '', '0 rings credited'),
(22, 1, 99876111, 12, 0, 47, 0, 65133, 8, 0, '', 'quest 65133 incomplete'),
(22, 1, 99876111, 12, 0, 48, 0, 422212, 0, 1, '', '1 rings credited'),
(22, 1, 99876112, 12, 0, 47, 0, 65133, 8, 0, '', 'quest 65133 incomplete'),
(22, 1, 99876112, 12, 0, 48, 0, 422212, 0, 2, '', '2 rings credited'),
(22, 1, 99876113, 12, 0, 47, 0, 65133, 8, 0, '', 'quest 65133 incomplete'),
(22, 1, 99876113, 12, 0, 48, 0, 422212, 0, 3, '', '3 rings credited'),
(22, 1, 99876114, 12, 0, 47, 0, 65133, 8, 0, '', 'quest 65133 incomplete'),
(22, 1, 99876114, 12, 0, 48, 0, 422212, 0, 4, '', '4 rings credited'),
(22, 1, 99876115, 12, 0, 47, 0, 77345, 8, 0, '', 'quest 77345 incomplete'),
(22, 1, 99876115, 12, 0, 48, 0, 437799, 0, 0, '', '0 rings credited'),
(22, 1, 99876116, 12, 0, 47, 0, 77345, 8, 0, '', 'quest 77345 incomplete'),
(22, 1, 99876116, 12, 0, 48, 0, 437799, 0, 1, '', '1 rings credited'),
(22, 1, 99876117, 12, 0, 47, 0, 77345, 8, 0, '', 'quest 77345 incomplete'),
(22, 1, 99876117, 12, 0, 48, 0, 437799, 0, 2, '', '2 rings credited'),
(22, 1, 99876118, 12, 0, 47, 0, 77345, 8, 0, '', 'quest 77345 incomplete'),
(22, 1, 99876118, 12, 0, 48, 0, 437799, 0, 3, '', '3 rings credited'),
(22, 1, 99876119, 12, 0, 47, 0, 77345, 8, 0, '', 'quest 77345 incomplete'),
(22, 1, 99876119, 12, 0, 48, 0, 437799, 0, 4, '', '4 rings credited'),
(22, 1, 99876120, 12, 0, 47, 0, 77345, 8, 0, '', 'quest 77345 incomplete'),
(22, 1, 99876120, 12, 0, 48, 0, 437799, 0, 5, '', '5 rings credited'),
(22, 1, 99876121, 12, 0, 47, 0, 77345, 8, 0, '', 'quest 77345 incomplete'),
(22, 1, 99876121, 12, 0, 48, 0, 437799, 0, 6, '', '6 rings credited'),
(22, 1, 99876122, 12, 0, 47, 0, 77345, 8, 0, '', 'quest 77345 incomplete'),
(22, 1, 99876122, 12, 0, 48, 0, 437799, 0, 7, '', '7 rings credited'),
(22, 1, 99876123, 12, 0, 47, 0, 65118, 8, 0, '', 'quest 65118 incomplete'),
(22, 1, 99876123, 12, 0, 48, 0, 422163, 0, 5, '', 'all 5 rings of 65118 credited'),
(22, 1, 99876123, 12, 1, 47, 0, 65120, 8, 0, '', 'quest 65120 incomplete'),
(22, 1, 99876123, 12, 1, 48, 0, 422183, 0, 5, '', 'all 5 rings of 65120 credited'),
(22, 1, 99876123, 12, 2, 47, 0, 65133, 8, 0, '', 'quest 65133 incomplete'),
(22, 1, 99876123, 12, 2, 48, 0, 422212, 0, 5, '', 'all 5 rings of 65133 credited'),
(22, 1, 99876123, 12, 3, 47, 0, 77345, 8, 0, '', 'quest 77345 incomplete'),
(22, 1, 99876123, 12, 3, 48, 0, 437799, 0, 8, '', 'all 8 rings of 77345 credited'),
(22, 1, 99876124, 12, 0, 47, 0, 68796, 8, 0, '', 'quest 68796 incomplete'),
(22, 1, 99876124, 12, 0, 48, 0, 431715, 0, 1, '', 'race started'),
(22, 1, 99876149, 12, 0, 47, 0, 68797, 8, 0, '', 'quest 68797 incomplete');

DELETE FROM `gameobject_template` WHERE `entry` IN (99876190, 99876191, 99876192, 99876193);
INSERT INTO `gameobject_template` (`entry`, `type`, `displayId`, `name`, `size`, `Data3`) VALUES
(99876190, 5, 75659, 'Skyriding Ring', 1, 1),
(99876191, 5, 75659, 'Skyriding Ring', 1, 1),
(99876192, 5, 75659, 'Skyriding Ring', 1, 1),
(99876193, 5, 75659, 'Skyriding Ring', 1, 1);

DELETE FROM `gameobject` WHERE `guid` BETWEEN 99876200 AND 99876232;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99876200, 99876190, 2444, 13644, 1917.6, 56, 270, 0.0260358, 0, 0, 0.0130175, 0.9999153, 120, 255, 1),
(99876201, 99876190, 2444, 13644, 1967.6, 59, 250, 0.062586, 0, 0, 0.0312879, 0.9995104, 120, 255, 1),
(99876202, 99876190, 2444, 13644, 2029.3, 63, 225, 0.0670136, 0, 0, 0.0335005, 0.9994387, 120, 255, 1),
(99876203, 99876190, 2444, 13644, 2086.8, 67, 201, 0.0471349, 0, 0, 0.0235653, 0.9997223, 120, 255, 1),
(99876204, 99876190, 2444, 13644, 2156.5, 69, 172, 0.0141634, 0, 0, 0.0070816, 0.9999749, 120, 255, 1),
(99876205, 99876191, 2444, 13644, 1843.6, 54, 290, 6.2675616, 0, 0, 0.0078118, -0.9999695, 120, 255, 1),
(99876206, 99876191, 2444, 13644, 1878, 54, 255, 0.0346482, 0, 0, 0.0173232, 0.9998499, 120, 255, 1),
(99876207, 99876191, 2444, 13644, 1959, 58, 198, 0.0480912, 0, 0, 0.0240433, 0.9997109, 120, 255, 1),
(99876208, 99876191, 2444, 13644, 2065, 63, 172, 0.0470856, 0, 0, 0.0235406, 0.9997229, 120, 255, 1),
(99876209, 99876191, 2444, 13644, 2150, 67, 160, 0.0367932, 0, 0, 0.0183956, 0.9998308, 120, 255, 1),
(99876210, 99876192, 2444, 13644, 1843.6, 54, 290, 6.262355, 0, 0, 0.010415, -0.9999458, 120, 255, 1),
(99876211, 99876192, 2444, 13644, 1862, 54, 262, 0.0325618, 0, 0, 0.0162802, 0.9998675, 120, 255, 1),
(99876212, 99876192, 2444, 13644, 1905, 56, 205, 0.0502721, 0, 0, 0.0251334, 0.9996841, 120, 255, 1),
(99876213, 99876192, 2444, 13644, 2021, 62, 128, 0.0510195, 0, 0, 0.025507, 0.9996746, 120, 255, 1),
(99876214, 99876192, 2444, 13644, 2140, 68, 122, 0.0338035, 0, 0, 0.016901, 0.9998572, 120, 255, 1),
(99876215, 99876193, 2444, 13644, 1994.7, 45.5, 235, 0, 0, 0, 0, 1, 120, 255, 1),
(99876216, 99876193, 2444, 13644, 2165.5, 55, 215, 0.3525554, 0, 0, 0.1753662, 0.9845033, 120, 255, 1),
(99876217, 99876193, 2444, 13644, 2357, 178.8, 200, 1.1010588, 0, 0, 0.5231385, 0.8522477, 120, 255, 1),
(99876218, 99876193, 2444, 13644, 2345, 408.6, 190, 2.0810411, 0, 0, 0.8626676, 0.5057712, 120, 255, 1),
(99876219, 99876193, 2444, 13644, 2161, 529, 185, 2.972371, 0, 0, 0.9964226, 0.0845099, 120, 255, 1),
(99876220, 99876193, 2444, 13644, 1971, 472.5, 180, 3.9187265, 0, 0, 0.9254529, -0.3788626, 120, 255, 1),
(99876221, 99876193, 2444, 13644, 1917, 289, 175, 4.8527022, 0, 0, 0.6557998, -0.7549348, 120, 255, 1),
(99876222, 99876193, 2444, 13644, 2019.7, 127.7, 165, 5.6675131, 0, 0, 0.3029972, -0.9529915, 120, 255, 1),
(99876230, 376883, 2444, 13644, 2278.04, -1251.988, 349.499, 2.83616, 0, 0, 0.9883614, 0.1521243, 120, 255, 1),
(99876231, 382115, 2444, 13644, 2278.04, -1251.988, 349.499, 2.83616, 0, 0, 0.9883614, 0.1521243, 120, 255, 1),
(99876232, 377584, 2444, 13644, 2278.0417, -1251.8125, 350.4591, 0.32772, 0, 0, 0.163126, 0.9866052, 120, 255, 1);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=32 AND `SourceGroup`=8 AND `SourceEntry` IN (99876190, 99876191, 99876192, 99876193);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(32, 8, 99876190, 0, 0, 47, 0, 65118, 8, 0, '', 'Skyriding rings of quest 65118: shown while it is incomplete'),
(32, 8, 99876191, 0, 0, 47, 0, 65120, 8, 0, '', 'Skyriding rings of quest 65120: shown while it is incomplete'),
(32, 8, 99876192, 0, 0, 47, 0, 65133, 8, 0, '', 'Skyriding rings of quest 65133: shown while it is incomplete'),
(32, 8, 99876193, 0, 0, 47, 0, 77345, 8, 0, '', 'Skyriding rings of quest 77345: shown while it is incomplete');

UPDATE `gameobject_template` SET `AIName`='SmartGameObjectAI' WHERE `entry`=376883;

DELETE FROM `smart_scripts` WHERE `source_type`=1 AND `entryorguid`=376883;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `target_type`, `target_param1`, `comment`) VALUES
(376883, 1, 0, 0, 64, 0, 0, 33, 193369, 0, 0, 7, 0, 'Rostrum of Transformation - On use - credit 193369 to the user (68797)');

UPDATE `creature_template` SET `npcflag`=16777216 WHERE `entry`=199684;

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry`=199684;
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES
(199684, 397361, 3, 0);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup`=199684;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(18, 199684, 397361, 0, 0, 47, 0, 68799, 8, 0, '', 'Relastrasza: the ride is offered while quest 68799 is incomplete');
