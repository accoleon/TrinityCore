-- Credits, loot, vendors and prerequisites of quests on the human guide routes.
-- Quests that ask the player to reach a place: a server areatrigger (sphere radius 10, z on the navmesh) gives the credit.
-- Client areatriggers (AreaTrigger.db2) of five exploration quests.
-- Free Your Mind, the Rest Follows (25298): the Twilight Servitor's menu 11281 holds the draught option.
-- Elementary! (25303): each crucible is activated by using it.
-- Fair Breeze, Light Bloom (86737): Rommath hands the arcane projector over when spoken to.
-- The Stoat Hunt (48077): the stoats are hunted, so they can be attacked.
-- Opals and Runes (79176): Bevrusi trades the quest's opal (218085) for the Speakeasy Passrune.
-- Assemble the Defenses (67033) and Ceremonial Drums (42622): loot under the chests' personal loot ids; the small drum's spawns.
-- Quests that lead to a zone's first quest are breadcrumbs, not its prerequisite; 27958 is offered while 27957 is open.
-- Breach (79105): the ten citizens at the guide's points; speaking to one casts the credit spell of label 3454 and he leaves.
-- What's Yours Is Mine (30945): its giver Steelbender Doshu, at the guide's point.
-- To Wake a Giant (78759): using the giant applies the salve and wakes him; both credits need a creature template.
-- Items that start a quest dropped only for a player already on a quest that asks for them, so the quest could not be taken.
-- The core itself stops the drop once the item's quest is taken.

DELETE FROM `areatrigger` WHERE `SpawnId` IN (99463001, 99463002, 99463003, 99463004, 99463005);
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `PosX`, `PosY`, `PosZ`, `Orientation`, `PhaseUseFlags`, `ScriptName`, `Comment`) VALUES
(99463001, 99463001, 1, 1643, 534, 870, 8.25, 0, 1, 'SmartAreaTriggerAI', 'A Very Precious Cargo (50002) - Find the Precious Cargo'),
(99463002, 99463002, 1, 0, 7276, -4217, 87.65, 0, 1, 'SmartAreaTriggerAI', 'Fair Breeze, Light Bloom (86737) - Reach Fairbreeze Village'),
(99463003, 99463003, 1, 0, 7293, -4254, 84.48, 0, 1, 'SmartAreaTriggerAI', 'Fair Breeze, Light Bloom (86737) - Reach Fairbreeze Village'),
(99463004, 99463004, 1, 2552, 3759, -3251, 342.46, 0, 1, 'SmartAreaTriggerAI', 'Thunderhead Butt (78294) - Durzan and Belzt reunited'),
(99463005, 99463005, 1, 2444, 3511, -1324, 103.86, 0, 1, 'SmartAreaTriggerAI', 'Without Purpose (70148) - Find Talon Ethrethi');

DELETE FROM `areatrigger_create_properties` WHERE `Id` IN (99463001, 99463002, 99463003, 99463004, 99463005);
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `ShapeData0`, `ShapeData1`) VALUES
(99463001, 1, 99463001, 1, 10, 10),
(99463002, 1, 99463002, 1, 10, 10),
(99463003, 1, 99463003, 1, 10, 10),
(99463004, 1, 99463004, 1, 10, 10),
(99463005, 1, 99463005, 1, 10, 10);

DELETE FROM `areatrigger_involvedrelation` WHERE `id` IN (5876, 6034, 6213, 6238, 6327);
INSERT INTO `areatrigger_involvedrelation` (`id`, `quest`) VALUES
(5876, 25325),
(6034, 26512),
(6213, 26930),
(6238, 27152),
(6327, 27704);

DELETE FROM `areatrigger_template` WHERE `Id` IN (99463001, 99463002, 99463003, 99463004, 99463005);
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`) VALUES
(99463001, 1),
(99463002, 1),
(99463003, 1),
(99463004, 1),
(99463005, 1);

DELETE FROM `conditions` WHERE (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`) IN ((15, 11281, 0), (22, 1, 39730), (22, 1, 39736), (22, 1, 39737), (22, 1, 39738), (22, 1, 217509), (22, 1, 222424), (22, 1, 222425), (22, 1, 222426), (22, 1, 222433), (22, 1, 222445), (22, 1, 222446), (22, 1, 222447), (22, 1, 222449), (22, 1, 222473), (22, 1, 222474), (22, 1, 236583));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(15, 11281, 0, 0, 0, 9, 0, 25298, 0, 0, '', 'Twilight Servitor - the draught is offered on quest 25298'),
(22, 1, 39730, 0, 0, 9, 0, 25303, 0, 0, '', 'Crucible - activated on quest 25303'),
(22, 1, 39736, 0, 0, 9, 0, 25303, 0, 0, '', 'Crucible - activated on quest 25303'),
(22, 1, 39737, 0, 0, 9, 0, 25303, 0, 0, '', 'Crucible - activated on quest 25303'),
(22, 1, 39738, 0, 0, 9, 0, 25303, 0, 0, '', 'Crucible - activated on quest 25303'),
(22, 1, 217509, 0, 0, 9, 0, 78759, 0, 0, '', 'Slumbering Mountain Giant - used on quest 78759'),
(22, 1, 222424, 0, 0, 9, 0, 79105, 0, 0, '', 'Sabriana Sorrowgaze - spoken to on quest 79105'),
(22, 1, 222425, 0, 0, 9, 0, 79105, 0, 0, '', 'Professor Pallin - spoken to on quest 79105'),
(22, 1, 222426, 0, 0, 9, 0, 79105, 0, 0, '', 'Lianna Tai - spoken to on quest 79105'),
(22, 1, 222433, 0, 0, 9, 0, 79105, 0, 0, '', 'Lucian Trias - spoken to on quest 79105'),
(22, 1, 222445, 0, 0, 9, 0, 79105, 0, 0, '', 'Amisi Azuregaze - spoken to on quest 79105'),
(22, 1, 222446, 0, 0, 9, 0, 79105, 0, 0, '', 'Sandra Bartan - spoken to on quest 79105'),
(22, 1, 222447, 0, 0, 9, 0, 79105, 0, 0, '', 'Ol\' Toomba - spoken to on quest 79105'),
(22, 1, 222449, 0, 0, 9, 0, 79105, 0, 0, '', 'Kizi Copperclip - spoken to on quest 79105'),
(22, 1, 222473, 0, 0, 9, 0, 79105, 0, 0, '', 'Fialla Sweetberry - spoken to on quest 79105'),
(22, 1, 222474, 0, 0, 9, 0, 79105, 0, 0, '', 'Glaciela Rimebang - spoken to on quest 79105'),
(22, 1, 236583, 0, 0, 9, 0, 86737, 0, 0, '', 'Grand Magister Rommath - spoken to on quest 86737');

DELETE FROM `creature` WHERE `guid` IN (99543320, 99543321, 99543322, 99543323, 99543324, 99543325, 99543326, 99543327, 99543328, 99543329, 99543330);
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `spawntimesecs`) VALUES
(99543320, 222425, 2731, 2317.78, -1528.12, 2029.4, 60),
(99543321, 222424, 2731, 2302.66, -1519.38, 2029, 60),
(99543322, 222426, 2731, 2293.84, -1529.47, 2028.3, 60),
(99543323, 222474, 2731, 2277.28, -1521.37, 2029.5, 60),
(99543324, 222446, 2731, 2299.3, -1480.06, 2033.3, 60),
(99543325, 222447, 2731, 2300.68, -1467.01, 2033.4, 60),
(99543326, 222445, 2731, 2276.56, -1464.04, 2033.7, 60),
(99543327, 222473, 2731, 2246.74, -1459.27, 2036.3, 60),
(99543328, 222433, 2731, 2225.32, -1461.88, 2037.3, 60),
(99543329, 222449, 2731, 2220.04, -1479.16, 2036.6, 60),
(99543330, 61496, 870, 4335.99, 874.3, 108.6, 120);

DELETE FROM `creature_loot_template` WHERE `Entry` IN (40905, 46590, 46920, 47014);
DELETE FROM `creature_loot_template` WHERE `ItemType`=0 AND (`Entry`, `Item`) IN ((71647, 114984), (71647, 116173), (72270, 115593), (72571, 113103), (72955, 114972), (72955, 115278), (72955, 115281), (72987, 115593), (73899, 116173), (74154, 113103), (74374, 114877), (74653, 116173), (74704, 116173), (75089, 115281), (75500, 115593), (75752, 115278), (75835, 115507), (76706, 115593), (76706, 116173), (76981, 115281), (77147, 116173), (77175, 114984), (77529, 114877), (77561, 115278), (77620, 114972), (77794, 114877), (77794, 115278), (77794, 115593), (77940, 114972), (77940, 115278), (77944, 114972), (77945, 114972), (77945, 115281), (77973, 115507), (77992, 115593), (78168, 116173), (78210, 114972), (78321, 115278), (78321, 115281), (78339, 115593), (78578, 115278), (78812, 116173), (78815, 116173), (78825, 114972), (79022, 114877), (79024, 115593), (79070, 115278), (79234, 114877), (79516, 114984), (79544, 115281), (79581, 115507), (79581, 116173), (79584, 115281), (79621, 115278), (79623, 114972), (79744, 115281), (79839, 115278), (80220, 113103), (80313, 115278), (80509, 115593), (80552, 115278), (80552, 115281), (80614, 115278), (80696, 114972), (81038, 115507), (81054, 115278), (81072, 114972), (81169, 114877), (81240, 116173), (81330, 113103), (81331, 115278), (81541, 114972), (81542, 113103), (81542, 115593), (81605, 114877), (81605, 114972), (81605, 115281), (81605, 115507), (81876, 114984), (81876, 115278), (82085, 114984), (82112, 114972), (82112, 115507), (82268, 113103), (82322, 114877), (82322, 115278), (82322, 115281), (82623, 114972), (82724, 114023), (82981, 115507), (83020, 115278), (83023, 114877), (83023, 115507), (83385, 115281), (83653, 113103), (83706, 115278), (84250, 114984), (84250, 115278), (84260, 113103), (84283, 113103), (84283, 115278), (84334, 115278), (84764, 113103), (84764, 114877), (84812, 115008), (84871, 114984), (84880, 114984), (84888, 114984), (84944, 113103), (84944, 114984), (84945, 114972), (84945, 115507), (85066, 114972), (85066, 115281), (85066, 116173), (85075, 115278), (85168, 113103), (85168, 115278), (85168, 115507), (85277, 115278), (85450, 113103), (85450, 115278), (85450, 115507), (85451, 115278), (85455, 115507), (85456, 114984), (85775, 116173), (85822, 115278), (85822, 115593), (86024, 115507), (86075, 115281), (86144, 113103), (86144, 115281), (86144, 115507), (86157, 116173), (86190, 114984), (86190, 115281), (86205, 115278), (86282, 113103), (86515, 116173), (86551, 114972), (86553, 115281), (86656, 114877), (86657, 114972), (86657, 115278), (86657, 115507), (87095, 115593), (87095, 116173), (87221, 113103), (87221, 114877), (87221, 114972), (87221, 114984), (87221, 115593), (87222, 115593), (87223, 114984), (87309, 114877), (87352, 113103), (87656, 115507), (88187, 114972), (88187, 115278), (89085, 114984), (89144, 115278), (89683, 116173), (89695, 113103), (89699, 114972), (89699, 115507), (89703, 115281), (89746, 114877), (89747, 115278), (89747, 116173), (89935, 113103), (89935, 114877), (89935, 115278), (90211, 114984), (90211, 116173), (90295, 113103), (90295, 114877), (90295, 114984), (90421, 115278), (90425, 114984), (90425, 115281), (90425, 116173), (90483, 113103), (90497, 113103), (90497, 115278), (90510, 114984), (90620, 113103), (91088, 114972), (91088, 115278), (91251, 115281), (91313, 116173), (91599, 115593), (91601, 114972), (91601, 114984), (91685, 115507), (91686, 115507), (91721, 116173), (91764, 115278), (92026, 116173), (92396, 115278), (92396, 115281), (92546, 114877), (92640, 115278), (92715, 115281), (92922, 114972), (93265, 115278), (161448, 174212), (161469, 174212), (161488, 174212), (161878, 175982), (163363, 175982), (184592, 189361), (186678, 191127), (186777, 193874), (187393, 191904), (189795, 191904), (191541, 194031), (191551, 194031), (193549, 194031), (211401, 210050), (215233, 212595), (215653, 217352), (217717, 214504), (217718, 214504), (217720, 214504), (217724, 214504), (217743, 214504), (217744, 214504), (217747, 214504), (225680, 224772), (225681, 224772), (225847, 226854));
INSERT INTO `creature_loot_template` (`Entry`, `ItemType`, `Item`, `Chance`, `Comment`) VALUES
(40905, 0, 55181, 100, NULL),
(46590, 0, 62483, 100, NULL),
(46920, 0, 62483, 100, NULL),
(47014, 0, 62483, 100, NULL),
(71647, 0, 114984, 100, ''),
(71647, 0, 116173, 100, ''),
(72270, 0, 115593, 100, ''),
(72571, 0, 113103, 100, ''),
(72955, 0, 114972, 100, ''),
(72955, 0, 115278, 100, ''),
(72955, 0, 115281, 100, ''),
(72987, 0, 115593, 100, ''),
(73899, 0, 116173, 100, ''),
(74154, 0, 113103, 100, ''),
(74374, 0, 114877, 100, ''),
(74653, 0, 116173, 100, ''),
(74704, 0, 116173, 100, ''),
(75089, 0, 115281, 100, ''),
(75500, 0, 115593, 100, ''),
(75752, 0, 115278, 100, ''),
(75835, 0, 115507, 100, ''),
(76706, 0, 115593, 100, ''),
(76706, 0, 116173, 100, ''),
(76981, 0, 115281, 100, ''),
(77147, 0, 116173, 100, ''),
(77175, 0, 114984, 100, ''),
(77529, 0, 114877, 100, ''),
(77561, 0, 115278, 100, ''),
(77620, 0, 114972, 100, ''),
(77794, 0, 114877, 100, ''),
(77794, 0, 115278, 100, ''),
(77794, 0, 115593, 100, ''),
(77940, 0, 114972, 100, ''),
(77940, 0, 115278, 100, ''),
(77944, 0, 114972, 100, ''),
(77945, 0, 114972, 100, ''),
(77945, 0, 115281, 100, ''),
(77973, 0, 115507, 100, ''),
(77992, 0, 115593, 100, ''),
(78168, 0, 116173, 100, ''),
(78210, 0, 114972, 100, ''),
(78321, 0, 115278, 100, ''),
(78321, 0, 115281, 100, ''),
(78339, 0, 115593, 100, ''),
(78578, 0, 115278, 100, ''),
(78812, 0, 116173, 100, ''),
(78815, 0, 116173, 100, ''),
(78825, 0, 114972, 100, ''),
(79022, 0, 114877, 100, ''),
(79024, 0, 115593, 100, ''),
(79070, 0, 115278, 100, ''),
(79234, 0, 114877, 100, ''),
(79516, 0, 114984, 100, ''),
(79544, 0, 115281, 100, ''),
(79581, 0, 115507, 100, ''),
(79581, 0, 116173, 100, ''),
(79584, 0, 115281, 100, ''),
(79621, 0, 115278, 100, ''),
(79623, 0, 114972, 100, ''),
(79744, 0, 115281, 100, ''),
(79839, 0, 115278, 100, ''),
(80220, 0, 113103, 100, ''),
(80313, 0, 115278, 100, ''),
(80509, 0, 115593, 100, ''),
(80552, 0, 115278, 100, ''),
(80552, 0, 115281, 100, ''),
(80614, 0, 115278, 100, ''),
(80696, 0, 114972, 100, ''),
(81038, 0, 115507, 100, ''),
(81054, 0, 115278, 100, ''),
(81072, 0, 114972, 100, ''),
(81169, 0, 114877, 100, ''),
(81240, 0, 116173, 100, ''),
(81330, 0, 113103, 100, ''),
(81331, 0, 115278, 100, ''),
(81541, 0, 114972, 100, ''),
(81542, 0, 113103, 100, ''),
(81542, 0, 115593, 100, ''),
(81605, 0, 114877, 100, ''),
(81605, 0, 114972, 100, ''),
(81605, 0, 115281, 100, ''),
(81605, 0, 115507, 100, ''),
(81876, 0, 114984, 100, ''),
(81876, 0, 115278, 100, ''),
(82085, 0, 114984, 100, ''),
(82112, 0, 114972, 100, ''),
(82112, 0, 115507, 100, ''),
(82268, 0, 113103, 100, ''),
(82322, 0, 114877, 100, ''),
(82322, 0, 115278, 100, ''),
(82322, 0, 115281, 100, ''),
(82623, 0, 114972, 100, ''),
(82724, 0, 114023, 100, ''),
(82981, 0, 115507, 100, ''),
(83020, 0, 115278, 100, ''),
(83023, 0, 114877, 100, ''),
(83023, 0, 115507, 100, ''),
(83385, 0, 115281, 100, ''),
(83653, 0, 113103, 100, ''),
(83706, 0, 115278, 100, ''),
(84250, 0, 114984, 100, ''),
(84250, 0, 115278, 100, ''),
(84260, 0, 113103, 100, ''),
(84283, 0, 113103, 100, ''),
(84283, 0, 115278, 100, ''),
(84334, 0, 115278, 100, ''),
(84764, 0, 113103, 100, ''),
(84764, 0, 114877, 100, ''),
(84812, 0, 115008, 100, ''),
(84871, 0, 114984, 100, ''),
(84880, 0, 114984, 100, ''),
(84888, 0, 114984, 100, ''),
(84944, 0, 113103, 100, ''),
(84944, 0, 114984, 100, ''),
(84945, 0, 114972, 100, ''),
(84945, 0, 115507, 100, ''),
(85066, 0, 114972, 100, ''),
(85066, 0, 115281, 100, ''),
(85066, 0, 116173, 100, ''),
(85075, 0, 115278, 100, ''),
(85168, 0, 113103, 100, ''),
(85168, 0, 115278, 100, ''),
(85168, 0, 115507, 100, ''),
(85277, 0, 115278, 100, ''),
(85450, 0, 113103, 100, ''),
(85450, 0, 115278, 100, ''),
(85450, 0, 115507, 100, ''),
(85451, 0, 115278, 100, ''),
(85455, 0, 115507, 100, ''),
(85456, 0, 114984, 100, ''),
(85775, 0, 116173, 100, ''),
(85822, 0, 115278, 100, ''),
(85822, 0, 115593, 100, ''),
(86024, 0, 115507, 100, ''),
(86075, 0, 115281, 100, ''),
(86144, 0, 113103, 100, ''),
(86144, 0, 115281, 100, ''),
(86144, 0, 115507, 100, ''),
(86157, 0, 116173, 100, ''),
(86190, 0, 114984, 100, ''),
(86190, 0, 115281, 100, ''),
(86205, 0, 115278, 100, ''),
(86282, 0, 113103, 100, ''),
(86515, 0, 116173, 100, ''),
(86551, 0, 114972, 100, ''),
(86553, 0, 115281, 100, ''),
(86656, 0, 114877, 100, ''),
(86657, 0, 114972, 100, ''),
(86657, 0, 115278, 100, ''),
(86657, 0, 115507, 100, ''),
(87095, 0, 115593, 100, ''),
(87095, 0, 116173, 100, ''),
(87221, 0, 113103, 100, ''),
(87221, 0, 114877, 100, ''),
(87221, 0, 114972, 100, ''),
(87221, 0, 114984, 100, ''),
(87221, 0, 115593, 100, ''),
(87222, 0, 115593, 100, ''),
(87223, 0, 114984, 100, ''),
(87309, 0, 114877, 100, ''),
(87352, 0, 113103, 100, ''),
(87656, 0, 115507, 100, ''),
(88187, 0, 114972, 100, ''),
(88187, 0, 115278, 100, ''),
(89085, 0, 114984, 100, ''),
(89144, 0, 115278, 100, ''),
(89683, 0, 116173, 100, ''),
(89695, 0, 113103, 100, ''),
(89699, 0, 114972, 100, ''),
(89699, 0, 115507, 100, ''),
(89703, 0, 115281, 100, ''),
(89746, 0, 114877, 100, ''),
(89747, 0, 115278, 100, ''),
(89747, 0, 116173, 100, ''),
(89935, 0, 113103, 100, ''),
(89935, 0, 114877, 100, ''),
(89935, 0, 115278, 100, ''),
(90211, 0, 114984, 100, ''),
(90211, 0, 116173, 100, ''),
(90295, 0, 113103, 100, ''),
(90295, 0, 114877, 100, ''),
(90295, 0, 114984, 100, ''),
(90421, 0, 115278, 100, ''),
(90425, 0, 114984, 100, ''),
(90425, 0, 115281, 100, ''),
(90425, 0, 116173, 100, ''),
(90483, 0, 113103, 100, ''),
(90497, 0, 113103, 100, ''),
(90497, 0, 115278, 100, ''),
(90510, 0, 114984, 100, ''),
(90620, 0, 113103, 100, ''),
(91088, 0, 114972, 100, ''),
(91088, 0, 115278, 100, ''),
(91251, 0, 115281, 100, ''),
(91313, 0, 116173, 100, ''),
(91599, 0, 115593, 100, ''),
(91601, 0, 114972, 100, ''),
(91601, 0, 114984, 100, ''),
(91685, 0, 115507, 100, ''),
(91686, 0, 115507, 100, ''),
(91721, 0, 116173, 100, ''),
(91764, 0, 115278, 100, ''),
(92026, 0, 116173, 100, ''),
(92396, 0, 115278, 100, ''),
(92396, 0, 115281, 100, ''),
(92546, 0, 114877, 100, ''),
(92640, 0, 115278, 100, ''),
(92715, 0, 115281, 100, ''),
(92922, 0, 114972, 100, ''),
(93265, 0, 115278, 100, ''),
(161448, 0, 174212, 100, ''),
(161469, 0, 174212, 100, ''),
(161488, 0, 174212, 100, ''),
(161878, 0, 175982, 100, ''),
(163363, 0, 175982, 100, ''),
(184592, 0, 189361, 100, ''),
(186678, 0, 191127, 100, ''),
(186777, 0, 193874, 100, ''),
(187393, 0, 191904, 100, ''),
(189795, 0, 191904, 100, ''),
(191541, 0, 194031, 100, ''),
(191551, 0, 194031, 100, ''),
(193549, 0, 194031, 100, ''),
(211401, 0, 210050, 0.0749608, ''),
(215233, 0, 212595, 87.413, ''),
(215653, 0, 217352, 68, ''),
(217717, 0, 214504, 100, ''),
(217718, 0, 214504, 100, ''),
(217720, 0, 214504, 100, ''),
(217724, 0, 214504, 100, ''),
(217743, 0, 214504, 100, ''),
(217744, 0, 214504, 100, ''),
(217747, 0, 214504, 100, ''),
(225680, 0, 224772, 8, ''),
(225681, 0, 224772, 11.3492, ''),
(225847, 0, 226854, 19.4354, '');
UPDATE `creature_loot_template` SET `QuestRequired`=0 WHERE `Entry`=37560 AND `ItemType`=0 AND `Item`=49932;
UPDATE `creature_loot_template` SET `QuestRequired`=0 WHERE `Entry`=37660 AND `ItemType`=0 AND `Item`=49932;
UPDATE `creature_loot_template` SET `QuestRequired`=0 WHERE `Entry`=37661 AND `ItemType`=0 AND `Item`=49932;
UPDATE `creature_loot_template` SET `QuestRequired`=0 WHERE `Entry`=42677 AND `ItemType`=0 AND `Item`=58117;
UPDATE `creature_loot_template` SET `QuestRequired`=0 WHERE `Entry`=45728 AND `ItemType`=0 AND `Item`=61310;
UPDATE `creature_loot_template` SET `QuestRequired`=0 WHERE `Entry`=45867 AND `ItemType`=0 AND `Item`=61378;
UPDATE `creature_loot_template` SET `QuestRequired`=0 WHERE `Entry`=45868 AND `ItemType`=0 AND `Item`=61378;
UPDATE `creature_loot_template` SET `QuestRequired`=0 WHERE `Entry`=45896 AND `ItemType`=0 AND `Item`=61505;
UPDATE `creature_loot_template` SET `QuestRequired`=0 WHERE `Entry`=47789 AND `ItemType`=0 AND `Item`=63250;

DELETE FROM `creature_template` WHERE `entry` IN (218046, 233300);
INSERT INTO `creature_template` (`entry`, `name`, `faction`, `unit_class`, `unit_flags2`, `type`, `flags_extra`) VALUES
(218046, 'Elemental Salve applied to Mountain Giant', 35, 1, 2048, 7, 128),
(233300, 'Mountain Giant woken up', 35, 1, 2048, 7, 128);
UPDATE `creature_template` SET `KillCredit1`=39719, `AIName`='SmartAI' WHERE `entry`=39644;
UPDATE `creature_template` SET `KillCredit1`=39727, `npcflag`=1, `unit_flags3`=0, `AIName`='SmartAI' WHERE `entry`=39730;
UPDATE `creature_template` SET `KillCredit1`=39739, `npcflag`=1, `unit_flags3`=0, `AIName`='SmartAI' WHERE `entry`=39736;
UPDATE `creature_template` SET `KillCredit1`=39741, `npcflag`=1, `unit_flags3`=0, `AIName`='SmartAI' WHERE `entry`=39737;
UPDATE `creature_template` SET `KillCredit1`=39740, `npcflag`=1, `unit_flags3`=0, `AIName`='SmartAI' WHERE `entry`=39738;
UPDATE `creature_template` SET `faction`=7, `BaseAttackTime`=2000 WHERE `entry`=125327;
UPDATE `creature_template` SET `faction`=35, `npcflag`=130 WHERE `entry`=217072;
UPDATE `creature_template` SET `npcflag`=1, `unit_flags3`=0, `AIName`='SmartAI' WHERE `entry`=217509;
UPDATE `creature_template` SET `faction`=35, `npcflag`=1, `AIName`='SmartAI' WHERE `entry` IN (222424, 222425, 222426, 222433, 222445, 222446, 222447, 222449, 222473, 222474, 236583);

DELETE FROM `creature_template_gossip` WHERE `CreatureID`=39644;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`, `VerifiedBuild`) VALUES
(39644, 11281, 48676);

DELETE FROM `creature_template_model` WHERE `CreatureID` IN (218046, 233300);
INSERT INTO `creature_template_model` (`CreatureID`, `Idx`, `CreatureDisplayID`, `Probability`) VALUES
(218046, 0, 11686, 1),
(233300, 0, 11686, 1);

DELETE FROM `gameobject` WHERE `guid` IN (99543300, 99543301, 99543302, 99543303, 99543304, 99543305);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99543300, 250905, 1220, 4016.9, 4306.92, 767.784, 0.767592, -0.374443, -0.92725, 60, 255, 1),
(99543301, 250905, 1220, 4044.76, 4339.15, 768.136, 4.74092, -0.696948, 0.717122, 60, 255, 1),
(99543302, 250905, 1220, 4101.54, 4336.33, 768.106, 5.43364, -0.412113, 0.911133, 60, 255, 1),
(99543303, 250905, 1220, 4257.69, 4284.65, 738.147, 4.77469, -0.68474, 0.728787, 60, 255, 1),
(99543304, 250905, 1220, 4248.57, 4255.62, 738.154, 1.71164, -0.755108, -0.6556, 60, 255, 1),
(99543305, 250905, 1220, 4227.78, 4243.89, 739.371, 1.67472, -0.74288, -0.669425, 60, 255, 1);

DELETE FROM `gameobject_loot_template` WHERE `Entry` IN (66503, 111808);
INSERT INTO `gameobject_loot_template` (`Entry`, `ItemType`, `Item`, `QuestRequired`) VALUES
(66503, 0, 138197, 1),
(111808, 0, 194512, 1);

DELETE FROM `gossip_menu_option` WHERE `MenuID`=11281;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`, `VerifiedBuild`) VALUES
(11281, 37486, 0, '<Administer the draught.>', 27326);

DELETE FROM `npc_vendor` WHERE `entry`=217072;
INSERT INTO `npc_vendor` (`entry`, `item`, `ExtendedCost`, `type`) VALUES
(217072, 217414, 8549, 1);

DELETE FROM `quest_template_addon` WHERE `ID` IN (27927, 28284, 28504, 28667, 28825);
INSERT INTO `quest_template_addon` (`ID`, `BreadcrumbForQuestId`) VALUES
(27927, 27713),
(28284, 27317),
(28504, 25478),
(28667, 28418),
(28825, 28826);
UPDATE `quest_template_addon` SET `PrevQuestID`=0 WHERE `ID` IN (25478, 26682, 27317, 27713, 27958, 28418, 28826);
UPDATE `quest_template_addon` SET `NextQuestID`=0, `BreadcrumbForQuestId`=26278 WHERE `ID` IN (26417, 28688);
UPDATE `quest_template_addon` SET `BreadcrumbForQuestId`=26682 WHERE `ID`=26701;

DELETE FROM `smart_scripts` WHERE (`entryorguid`, `source_type`) IN ((39644, 0), (39730, 0), (39736, 0), (39737, 0), (39738, 0), (217509, 0), (222424, 0), (222425, 0), (222426, 0), (222433, 0), (222445, 0), (222446, 0), (222447, 0), (222449, 0), (222473, 0), (222474, 0), (236583, 0), (99463001, 12), (99463002, 12), (99463003, 12), (99463004, 12), (99463005, 12));
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(39644, 0, 0, 1, 62, 11281, 72, 0, 0, 7, 'Twilight Servitor - On Gossip Option 0 Selected - Close Gossip'),
(39644, 0, 1, 2, 61, 0, 33, 39719, 0, 7, 'Twilight Servitor - On Link - Quest Credit \'Free Your Mind, the Rest Follows\''),
(39644, 0, 2, 0, 61, 0, 41, 1, 20, 1, 'Twilight Servitor - On Link - Despawn, Respawn In 20 s'),
(39730, 0, 0, 1, 64, 0, 72, 0, 0, 7, 'Crucible of Fire - On Gossip Hello - Close Gossip'),
(39730, 0, 1, 0, 61, 0, 33, 39727, 0, 7, 'Crucible of Fire - On Link - Quest Credit \'Elementary!\''),
(39736, 0, 0, 1, 64, 0, 72, 0, 0, 7, 'Crucible of Air - On Gossip Hello - Close Gossip'),
(39736, 0, 1, 0, 61, 0, 33, 39739, 0, 7, 'Crucible of Air - On Link - Quest Credit \'Elementary!\''),
(39737, 0, 0, 1, 64, 0, 72, 0, 0, 7, 'Crucible of Earth - On Gossip Hello - Close Gossip'),
(39737, 0, 1, 0, 61, 0, 33, 39741, 0, 7, 'Crucible of Earth - On Link - Quest Credit \'Elementary!\''),
(39738, 0, 0, 1, 64, 0, 72, 0, 0, 7, 'Crucible of Water - On Gossip Hello - Close Gossip'),
(39738, 0, 1, 0, 61, 0, 33, 39740, 0, 7, 'Crucible of Water - On Link - Quest Credit \'Elementary!\''),
(217509, 0, 0, 1, 64, 0, 72, 0, 0, 7, 'Slumbering Mountain Giant - On Gossip Hello - Close Gossip'),
(217509, 0, 1, 2, 61, 0, 33, 218046, 0, 7, 'Slumbering Mountain Giant - On Link - Quest Credit \'To Wake a Giant\' (salve)'),
(217509, 0, 2, 0, 61, 0, 33, 233300, 0, 7, 'Slumbering Mountain Giant - On Link - Quest Credit \'To Wake a Giant\' (woken up)'),
(222424, 0, 0, 1, 64, 0, 72, 0, 0, 7, 'Sabriana Sorrowgaze - On Gossip Hello - Close Gossip'),
(222424, 0, 1, 2, 61, 0, 134, 447052, 2, 7, 'Sabriana Sorrowgaze - On Link - Invoker Casts The \'Citizens saved\' Credit'),
(222424, 0, 2, 0, 61, 0, 41, 1, 20, 1, 'Sabriana Sorrowgaze - On Link - Despawn, Respawn In 20 s'),
(222425, 0, 0, 1, 64, 0, 72, 0, 0, 7, 'Professor Pallin - On Gossip Hello - Close Gossip'),
(222425, 0, 1, 2, 61, 0, 134, 447052, 2, 7, 'Professor Pallin - On Link - Invoker Casts The \'Citizens saved\' Credit'),
(222425, 0, 2, 0, 61, 0, 41, 1, 20, 1, 'Professor Pallin - On Link - Despawn, Respawn In 20 s'),
(222426, 0, 0, 1, 64, 0, 72, 0, 0, 7, 'Lianna Tai - On Gossip Hello - Close Gossip'),
(222426, 0, 1, 2, 61, 0, 134, 447052, 2, 7, 'Lianna Tai - On Link - Invoker Casts The \'Citizens saved\' Credit'),
(222426, 0, 2, 0, 61, 0, 41, 1, 20, 1, 'Lianna Tai - On Link - Despawn, Respawn In 20 s'),
(222433, 0, 0, 1, 64, 0, 72, 0, 0, 7, 'Lucian Trias - On Gossip Hello - Close Gossip'),
(222433, 0, 1, 2, 61, 0, 134, 447052, 2, 7, 'Lucian Trias - On Link - Invoker Casts The \'Citizens saved\' Credit'),
(222433, 0, 2, 0, 61, 0, 41, 1, 20, 1, 'Lucian Trias - On Link - Despawn, Respawn In 20 s'),
(222445, 0, 0, 1, 64, 0, 72, 0, 0, 7, 'Amisi Azuregaze - On Gossip Hello - Close Gossip'),
(222445, 0, 1, 2, 61, 0, 134, 447052, 2, 7, 'Amisi Azuregaze - On Link - Invoker Casts The \'Citizens saved\' Credit'),
(222445, 0, 2, 0, 61, 0, 41, 1, 20, 1, 'Amisi Azuregaze - On Link - Despawn, Respawn In 20 s'),
(222446, 0, 0, 1, 64, 0, 72, 0, 0, 7, 'Sandra Bartan - On Gossip Hello - Close Gossip'),
(222446, 0, 1, 2, 61, 0, 134, 447052, 2, 7, 'Sandra Bartan - On Link - Invoker Casts The \'Citizens saved\' Credit'),
(222446, 0, 2, 0, 61, 0, 41, 1, 20, 1, 'Sandra Bartan - On Link - Despawn, Respawn In 20 s'),
(222447, 0, 0, 1, 64, 0, 72, 0, 0, 7, 'Ol\' Toomba - On Gossip Hello - Close Gossip'),
(222447, 0, 1, 2, 61, 0, 134, 447052, 2, 7, 'Ol\' Toomba - On Link - Invoker Casts The \'Citizens saved\' Credit'),
(222447, 0, 2, 0, 61, 0, 41, 1, 20, 1, 'Ol\' Toomba - On Link - Despawn, Respawn In 20 s'),
(222449, 0, 0, 1, 64, 0, 72, 0, 0, 7, 'Kizi Copperclip - On Gossip Hello - Close Gossip'),
(222449, 0, 1, 2, 61, 0, 134, 447052, 2, 7, 'Kizi Copperclip - On Link - Invoker Casts The \'Citizens saved\' Credit'),
(222449, 0, 2, 0, 61, 0, 41, 1, 20, 1, 'Kizi Copperclip - On Link - Despawn, Respawn In 20 s'),
(222473, 0, 0, 1, 64, 0, 72, 0, 0, 7, 'Fialla Sweetberry - On Gossip Hello - Close Gossip'),
(222473, 0, 1, 2, 61, 0, 134, 447052, 2, 7, 'Fialla Sweetberry - On Link - Invoker Casts The \'Citizens saved\' Credit'),
(222473, 0, 2, 0, 61, 0, 41, 1, 20, 1, 'Fialla Sweetberry - On Link - Despawn, Respawn In 20 s'),
(222474, 0, 0, 1, 64, 0, 72, 0, 0, 7, 'Glaciela Rimebang - On Gossip Hello - Close Gossip'),
(222474, 0, 1, 2, 61, 0, 134, 447052, 2, 7, 'Glaciela Rimebang - On Link - Invoker Casts The \'Citizens saved\' Credit'),
(222474, 0, 2, 0, 61, 0, 41, 1, 20, 1, 'Glaciela Rimebang - On Link - Despawn, Respawn In 20 s'),
(236583, 0, 0, 1, 64, 0, 72, 0, 0, 7, 'Grand Magister Rommath - On Gossip Hello - Close Gossip'),
(236583, 0, 1, 0, 61, 0, 33, 236583, 0, 7, 'Grand Magister Rommath - On Link - Quest Credit \'Fair Breeze, Light Bloom\''),
(99463001, 12, 0, 0, 46, 0, 33, 132725, 0, 7, 'A Very Precious Cargo (50002) - Find the Precious Cargo'),
(99463002, 12, 0, 0, 46, 0, 33, 239973, 0, 7, 'Fair Breeze, Light Bloom (86737) - Reach Fairbreeze Village'),
(99463003, 12, 0, 0, 46, 0, 33, 239973, 0, 7, 'Fair Breeze, Light Bloom (86737) - Reach Fairbreeze Village'),
(99463004, 12, 0, 1, 46, 0, 33, 223398, 0, 7, 'Thunderhead Butt (78294) - Durzan and Belzt reunited'),
(99463004, 12, 1, 0, 61, 0, 33, 213690, 0, 7, 'Thunderhead Butt (78294) - Durzan and Belzt reunited'),
(99463005, 12, 0, 0, 46, 0, 33, 194289, 0, 7, 'Without Purpose (70148) - Find Talon Ethrethi');
