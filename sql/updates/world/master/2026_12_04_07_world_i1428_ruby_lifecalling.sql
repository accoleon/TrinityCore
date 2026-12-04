-- Ruby Lifeshrine, A Ruby Lifecalling 66825 (Lifecaller Tzadrak 191025): "Callings chosen", kill credit 196830 x4.
--
-- * The four tools on the table (goobers, type 10) had no spawn. Spawned at the sniffed positions
--   (stefalwow TheWakingShores_OSpawns.sql, build 67451), which match the Zygor points 61.85,73.78 / 73.81 /
--   73.85 / 73.87 converted with UiMapAssignment 66185 (UiMap 2022 -> map 2444) to within 0.6 yards.
-- * Whelptender's Watering Can 377300 had goober questID (Data1) 0; it gets 66825 like the other three, so it
--   is usable only while the quest is in progress.
-- * Using a tool already credits its "[DNT] ... presented" gameobject objective (goober KillCreditGO). Nothing
--   credited 196830 or the hidden per-tool credits; each tool's OnGossipHello now gives the user kill credit
--   196830 and its own hidden credit (Rake 191467, Jar 191466, Lasso 191461, Watering Can 191468), once per
--   tool: only while 66825 is taken and that tool's "presented" objective is still 0.
-- Gameobject guids 99466440-99466443 (block 99466440-99466459 reserved for this migration).

-- Watering Can: quest id like the other three tools
UPDATE `gameobject_template` SET `Data1` = 66825 WHERE `entry` = 377300;
UPDATE `gameobject_template` SET `AIName` = 'SmartGameObjectAI', `ScriptName` = '' WHERE `entry` IN (377298, 377300, 377301, 377302);

-- Tools: use -> Callings chosen 196830 + the tool's hidden credit
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (377298, 377300, 377301, 377302) AND `source_type` = 1;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(377302, 1, 0, 1, 64, 0, 100, 0, 1, 0, 0, 0, 0, 33, 196830, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Gardener''s Trusty Rake - On use - Invoker kill credit Calling chosen 196830'),
(377302, 1, 1, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 33, 191467, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Gardener''s Trusty Rake - Linked - Invoker kill credit Flowery Graduated 191467'),
(377301, 1, 0, 1, 64, 0, 100, 0, 1, 0, 0, 0, 0, 33, 196830, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Reinforced Hornstrider Lasso - On use - Invoker kill credit Calling chosen 196830'),
(377301, 1, 1, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 33, 191461, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Reinforced Hornstrider Lasso - Linked - Invoker kill credit Eager Graduated 191461'),
(377300, 1, 0, 1, 64, 0, 100, 0, 1, 0, 0, 0, 0, 33, 196830, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Whelptender''s Watering Can - On use - Invoker kill credit Calling chosen 196830'),
(377300, 1, 1, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 33, 191468, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Whelptender''s Watering Can - Linked - Invoker kill credit Caring Graduated 191468'),
(377298, 1, 0, 1, 64, 0, 100, 0, 1, 0, 0, 0, 0, 33, 196830, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Shimmery Jar of Fireflies - On use - Invoker kill credit Calling chosen 196830'),
(377298, 1, 1, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 33, 191466, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Shimmery Jar of Fireflies - Linked - Invoker kill credit Froggy Graduated 191466');

-- Tools: credit only on 66825 and only while the tool's "presented" objective is 0
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND `SourceEntry` IN (377298, 377300, 377301, 377302) AND `SourceId` = 1;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(22, 1, 377302, 1, 0, 9, 0, 66825, 0, 0, 0, 'Gardener''s Trusty Rake - credit: A Ruby Lifecalling 66825 taken'),
(22, 1, 377302, 1, 0, 48, 0, 430388, 0, 0, 0, 'Gardener''s Trusty Rake - credit: Rake presented still 0'),
(22, 1, 377301, 1, 0, 9, 0, 66825, 0, 0, 0, 'Reinforced Hornstrider Lasso - credit: A Ruby Lifecalling 66825 taken'),
(22, 1, 377301, 1, 0, 48, 0, 430382, 0, 0, 0, 'Reinforced Hornstrider Lasso - credit: Lasso presented still 0'),
(22, 1, 377300, 1, 0, 9, 0, 66825, 0, 0, 0, 'Whelptender''s Watering Can - credit: A Ruby Lifecalling 66825 taken'),
(22, 1, 377300, 1, 0, 48, 0, 430383, 0, 0, 0, 'Whelptender''s Watering Can - credit: Watering Can presented still 0'),
(22, 1, 377298, 1, 0, 9, 0, 66825, 0, 0, 0, 'Shimmery Jar of Fireflies - credit: A Ruby Lifecalling 66825 taken'),
(22, 1, 377298, 1, 0, 48, 0, 430380, 0, 0, 0, 'Shimmery Jar of Fireflies - credit: Jar presented still 0');

-- Tools: spawns on the Ruby Lifeshrine table
DELETE FROM `gameobject` WHERE `guid` BETWEEN 99466440 AND 99466443;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(99466440, 377302, 2444, 13644, 13727, '0', 0, 0, 0, -1, 1446.7916, -279.1771, 331.6569, 2.4201298, 0.4494176, 0.5472803, -0.4493303, 0.5446194, 30, 255, 1, '', NULL, 67451), -- Gardener's Trusty Rake
(99466441, 377301, 2444, 13644, 13727, '0', 0, 0, 0, -1, 1445.4427, -279.7639, 331.6220, 0, 0, 0, 0, 1, 30, 255, 1, '', NULL, 67451), -- Reinforced Hornstrider Lasso
(99466442, 377300, 2444, 13644, 13727, '0', 0, 0, 0, -1, 1443.7969, -279.8646, 331.6220, 1.1510136, 0, 0, 0.5442600, 0.8389165, 30, 255, 1, '', NULL, 67451), -- Whelptender's Watering Can
(99466443, 377298, 2444, 13644, 13727, '0', 0, 0, 0, -1, 1442.2760, -280.1910, 331.6219, 0, 0, 0, 0, 1, 30, 255, 1, '', NULL, 67451); -- Shimmery Jar of Fireflies

-- ---------------------------------------------------------------------------------------------------------------
-- The guide's next rows (step_order 209-290, Ruby Lifeshrine to the Skytop Observatory), same classes of missing
-- world data. Sources: the quest NPCs' positions from the stefalwow sniff (TheWakingShores_Spawns.sql /
-- TheWakingShores_OSpawns.sql, build 67451); quest giver / ender and gossip option ids and texts from the Zygor
-- guide (ZygorLevelingCommonDRAGON.lua: the talk NPC of each accept / turnin line, the |gossip N lines).
-- Ids: creature guids 99466440-99466448, gameobject guids 99466444-99466456, gossip MenuIDs 91440-91449.
-- ---------------------------------------------------------------------------------------------------------------

-- Quest NPCs with no spawn: Xius, Akxall, Mother Elion, Zahkrana (66115), Amella (70061), Lord Andestrasz 193287
-- (68795 / dragonriding lessons, both sniffed spots), Celormu 198040 (68796), Lord Andestrasz 193359 (Skytop).
DELETE FROM `creature` WHERE `guid` BETWEEN 99466440 AND 99466448;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curHealthPct`, `MovementType`, `npcflag`, `unit_flags`, `unit_flags2`, `unit_flags3`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(99466440, 189261, 2444, 13644, 13727, '0', 0, 0, 0, -1, 0, 0, 1433.0260, -188.5955, 337.5871, 2.6360390, 300, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 67451), -- Xius
(99466441, 189262, 2444, 13644, 13727, '0', 0, 0, 0, -1, 0, 0, 1519.6510, -82.7431, 337.4099, 2.6059713, 300, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 67451), -- Akxall
(99466442, 185904, 2444, 13644, 13727, '0', 0, 0, 0, -1, 0, 0, 1717.0712, -260.3507, 337.2713, 1.9536203, 300, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 67451), -- Mother Elion
(99466443, 189260, 2444, 13644, 13727, '0', 0, 0, 0, -1, 0, 0, 1625.3281, -353.8090, 337.5871, 5.3898406, 300, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 67451), -- Zahkrana
(99466444, 194174, 2444, 13644, 13727, '0', 0, 0, 0, -1, 0, 0, 1618.2153, -306.3403, 333.5755, 6.1842604, 300, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 67451), -- Amella
(99466445, 193287, 2444, 13644, 13727, '0', 0, 0, 0, -1, 0, 0, 1800.9774, -2.5816, 312.5368, 2.9563539, 300, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 67451), -- Lord Andestrasz (platform)
(99466446, 193287, 2444, 13644, 13727, '0', 0, 0, 0, -1, 0, 0, 1813.9723, 54.5451, 313.0066, 4.0137663, 300, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 67451), -- Lord Andestrasz (lessons)
(99466447, 198040, 2444, 13644, 13727, '0', 0, 0, 0, -1, 0, 0, 1822.6302, 48.9931, 313.4568, 3.4557519, 300, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 67451), -- Celormu
(99466448, 193359, 2444, 13644, 13724, '0', 0, 0, 0, -1, 0, 0, 2447.9531, -1343.7709, 363.2315, 2.9842913, 300, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 67451); -- Lord Andestrasz (Skytop Observatory)

-- Quest givers and enders the guide talks to that had no relation row
DELETE FROM `creature_queststarter` WHERE (`id`, `quest`) IN ((194174, 70061), (193287, 65133), (193287, 77345), (193287, 68796), (193359, 68797), (193359, 68798), (193359, 68799), (187290, 66931));
INSERT INTO `creature_queststarter` (`id`, `quest`, `VerifiedBuild`) VALUES
(194174, 70061, 0), (193287, 65133, 0), (193287, 77345, 0), (193287, 68796, 0), (193359, 68797, 0), (193359, 68798, 0), (193359, 68799, 0), (187290, 66931, 0);
DELETE FROM `creature_questender` WHERE (`id`, `quest`) IN ((191025, 66825), (192674, 70058), (189260, 66115), (194076, 70132), (193287, 68795), (183141, 65118), (183141, 65120), (183141, 65133), (183141, 77345), (193359, 68796), (193359, 68797), (193359, 68798), (190866, 70351), (190866, 66827), (191768, 70061), (187290, 68799), (192574, 67564));
INSERT INTO `creature_questender` (`id`, `quest`, `VerifiedBuild`) VALUES
(191025, 66825, 0), (192674, 70058, 0), (189260, 66115, 0), (194076, 70132, 0), (193287, 68795, 0), (183141, 65118, 0), (183141, 65120, 0), (183141, 65133, 0), (183141, 77345, 0), (193359, 68796, 0), (193359, 68797, 0), (193359, 68798, 0), (190866, 70351, 0), (190866, 66827, 0), (191768, 70061, 0), (187290, 68799, 0), (192574, 67564, 0);

-- npcflag: questgiver (2) on the new givers / enders, gossip (1) on the NPCs the guide talks to through a gossip option
UPDATE `creature_template` SET `npcflag` = `npcflag` | 2 WHERE `entry` IN (192674, 189260, 194174, 183141, 193359, 191768);
UPDATE `creature_template` SET `npcflag` = `npcflag` | 1 WHERE `entry` IN (185904, 189260, 189261, 189262, 193287, 193987, 193995, 198605);

-- Gossip: The Mandate of the Red 66115 (Speak to ...), Skyriding 68795 (Lord Andestrasz), Friend on the Mend 70058
-- (Scrap of Fabric 198344 from Valdestrasz / Tirastrasza / Rathestrasz).
DELETE FROM `gossip_menu` WHERE `MenuID` BETWEEN 91440 AND 91447;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES
(91440, 68, 0), (91441, 68, 0), (91442, 68, 0), (91443, 68, 0), (91444, 68, 0), (91445, 68, 0), (91446, 68, 0), (91447, 68, 0);
DELETE FROM `gossip_menu_option` WHERE `MenuID` BETWEEN 91440 AND 91447;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionNpc`, `OptionText`, `OptionBroadcastTextID`, `Language`, `Flags`, `ActionMenuID`, `ActionPoiID`, `GossipNpcOptionID`, `BoxCoded`, `BoxMoney`, `BoxText`, `BoxBroadcastTextID`, `SpellID`, `OverrideIconID`, `VerifiedBuild`) VALUES
(91440, 55288, 0, 0, 'What do you do here?', 0, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 0),
(91441, 55289, 0, 0, 'Why are there so few eggs here?', 0, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 0),
(91442, 55258, 0, 0, 'Why do you stay here, if you have no eggs to rear?', 0, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 0),
(91443, 55290, 0, 0, 'How do you care for these eggs?', 0, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 0),
(91444, 55643, 0, 0, 'Tell me about dragonriding.', 0, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 0),
(91445, 56425, 0, 0, 'Do you have any spare scraps of fabric?', 0, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 0),
(91446, 56428, 0, 0, 'Do you have any spare scraps of fabric?', 0, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 0),
(91447, 56424, 0, 0, 'Do you have any spare scraps of fabric?', 0, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 0);
DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (189261, 189262, 185904, 189260, 193287, 193987, 198605, 193995);
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`, `VerifiedBuild`) VALUES
(189261, 91440, 0), (189262, 91441, 0), (185904, 91442, 0), (189260, 91443, 0), (193287, 91444, 0), (193987, 91445, 0), (198605, 91446, 0), (193995, 91447, 0);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 15 AND `SourceGroup` BETWEEN 91440 AND 91447 AND `SourceEntry` = 0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(15, 91440, 0, 0, 0, 47, 0, 66115, 8, 0, 0, 'Xius gossip: 66115 incomplete'),
(15, 91440, 0, 0, 0, 48, 0, 427108, 0, 0, 0, 'Xius gossip: Speak to Xius still 0'),
(15, 91441, 0, 0, 0, 47, 0, 66115, 8, 0, 0, 'Akxall gossip: 66115 incomplete'),
(15, 91441, 0, 0, 0, 48, 0, 427109, 0, 0, 0, 'Akxall gossip: Speak to Akxall still 0'),
(15, 91442, 0, 0, 0, 47, 0, 66115, 8, 0, 0, 'Mother Elion gossip: 66115 incomplete'),
(15, 91442, 0, 0, 0, 48, 0, 427106, 0, 0, 0, 'Mother Elion gossip: Speak to Mother Elion still 0'),
(15, 91443, 0, 0, 0, 47, 0, 66115, 8, 0, 0, 'Zahkrana gossip: 66115 incomplete'),
(15, 91443, 0, 0, 0, 48, 0, 427107, 0, 0, 0, 'Zahkrana gossip: Speak to Zahkrana still 0'),
(15, 91444, 0, 0, 0, 47, 0, 68795, 8, 0, 0, 'Lord Andestrasz gossip: 68795 incomplete'),
(15, 91444, 0, 0, 0, 48, 0, 429384, 0, 0, 0, 'Lord Andestrasz gossip: Speak to Lord Andestrasz still 0'),
(15, 91445, 0, 0, 0, 47, 0, 70058, 8, 0, 0, 'Valdestrasz gossip: 70058 incomplete'),
(15, 91445, 0, 0, 0, 48, 0, 429786, 0, 0, 0, 'Valdestrasz gossip: its scrap not given yet'),
(15, 91446, 0, 0, 0, 47, 0, 70058, 8, 0, 0, 'Tirastrasza gossip: 70058 incomplete'),
(15, 91446, 0, 0, 0, 48, 0, 429787, 0, 0, 0, 'Tirastrasza gossip: its scrap not given yet'),
(15, 91447, 0, 0, 0, 47, 0, 70058, 8, 0, 0, 'Rathestrasz gossip: 70058 incomplete'),
(15, 91447, 0, 0, 0, 48, 0, 429785, 0, 0, 0, 'Rathestrasz gossip: its scrap not given yet');

-- Gossip option selected -> kill credit of the NPC's own entry (the objective's ObjectID); the fabric NPCs give one
-- Scrap of Fabric 198344 and their hidden credit (their gossip-hello credit rows 103 move to the option).
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` IN (189261, 189262, 185904, 189260, 193287);
DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` IN (189261, 189262, 185904, 189260, 193287);
DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` IN (193987, 198605, 193995) AND `id` IN (0, 1, 2, 103);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(189261, 0, 0, 1, 62, 0, 100, 0, 91440, 0, 0, 0, 0, 33, 189261, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Xius - On gossip option 55288 selected - Invoker kill credit 189261'),
(189261, 0, 1, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Xius - Linked - close gossip'),
(189262, 0, 0, 1, 62, 0, 100, 0, 91441, 0, 0, 0, 0, 33, 189262, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Akxall - On gossip option 55289 selected - Invoker kill credit 189262'),
(189262, 0, 1, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Akxall - Linked - close gossip'),
(185904, 0, 0, 1, 62, 0, 100, 0, 91442, 0, 0, 0, 0, 33, 185904, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Mother Elion - On gossip option 55258 selected - Invoker kill credit 185904'),
(185904, 0, 1, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Mother Elion - Linked - close gossip'),
(189260, 0, 0, 1, 62, 0, 100, 0, 91443, 0, 0, 0, 0, 33, 189260, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Zahkrana - On gossip option 55290 selected - Invoker kill credit 189260'),
(189260, 0, 1, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Zahkrana - Linked - close gossip'),
(193287, 0, 0, 1, 62, 0, 100, 0, 91444, 0, 0, 0, 0, 33, 193287, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Lord Andestrasz - On gossip option 55643 selected - Invoker kill credit 193287'),
(193287, 0, 1, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Lord Andestrasz - Linked - close gossip'),
(193987, 0, 0, 1, 62, 0, 100, 0, 91445, 0, 0, 0, 0, 56, 198344, 1, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Valdestrasz - On gossip option 56425 selected - Invoker add Scrap of Fabric 198344'),
(193987, 0, 1, 2, 61, 0, 100, 0, 0, 0, 0, 0, 0, 33, 193987, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Valdestrasz - Linked - Invoker kill credit 193987'),
(193987, 0, 2, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Valdestrasz - Linked - close gossip'),
(198605, 0, 0, 1, 62, 0, 100, 0, 91446, 0, 0, 0, 0, 56, 198344, 1, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Tirastrasza - On gossip option 56428 selected - Invoker add Scrap of Fabric 198344'),
(198605, 0, 1, 2, 61, 0, 100, 0, 0, 0, 0, 0, 0, 33, 198605, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Tirastrasza - Linked - Invoker kill credit 198605'),
(198605, 0, 2, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Tirastrasza - Linked - close gossip'),
(193995, 0, 0, 1, 62, 0, 100, 0, 91447, 0, 0, 0, 0, 56, 198344, 1, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Rathestrasz - On gossip option 56424 selected - Invoker add Scrap of Fabric 198344'),
(193995, 0, 1, 2, 61, 0, 100, 0, 0, 0, 0, 0, 0, 33, 193995, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Rathestrasz - Linked - Invoker kill credit 193995'),
(193995, 0, 2, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Rathestrasz - Linked - close gossip');

-- Friend on the Mend 70058: Soft Ruby Feather 379037 (x5) and Glass Bead 379040 had no spawn and no loot id. Each
-- gets the Consumable chest flag (Data20 0x1, next to the sniffed 0x800): a looted feather despawns until its respawn
-- instead of being re-lootable by the same player at once.
UPDATE `gameobject_template` SET `Data1` = `entry`, `Data3` = 0, `Data20` = `Data20` | 1 WHERE `entry` IN (379037, 379040);
DELETE FROM `gameobject_loot_template` WHERE `Entry` IN (379037, 379040);
INSERT INTO `gameobject_loot_template` (`Entry`, `ItemType`, `Item`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`, `Comment`) VALUES
(379037, 0, 198343, 100, 1, 1, 0, 1, 1, 'Soft Ruby Feather'),
(379040, 0, 198345, 100, 1, 1, 0, 1, 1, 'Glass Bead');
DELETE FROM `gameobject` WHERE `guid` BETWEEN 99466444 AND 99466456;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(99466444, 379040, 2444, 13644, 13727, '0', 0, 0, 0, -1, 1577.5017, -116.9201, 332.2895, 3.5534053, 0, 0, -0.9788761, 0.2044543, 30, 255, 1, '', NULL, 67451), -- Glass Bead
(99466445, 379037, 2444, 13644, 13727, '0', 0, 0, 0, -1, 1634.2656, -279.3976, 332.3378, 1.1891547, 0, 0, 0.5601587, 0.8283853, 30, 255, 1, '', NULL, 67451),
(99466446, 379037, 2444, 13644, 13727, '0', 0, 0, 0, -1, 1651.0469, -278.6667, 331.7356, 5.4615946, 0, 0, -0.3993387, 0.9168035, 30, 255, 1, '', NULL, 67451),
(99466447, 379037, 2444, 13644, 13727, '0', 0, 0, 0, -1, 1662.2048, -213.6580, 330.0761, 6.2027388, 0, 0, -0.0402126, 0.9991912, 30, 255, 1, '', NULL, 67451),
(99466448, 379037, 2444, 13644, 13727, '0', 0, 0, 0, -1, 1682.3420, -228.8125, 329.9167, 3.4515209, 0, 0, -0.9880171, 0.1543446, 30, 255, 1, '', NULL, 67451),
(99466449, 379037, 2444, 13644, 13727, '0', 0, 0, 0, -1, 1630.7830, -269.6910, 331.6694, 5.5037947, 0, 0, -0.3799067, 0.9250248, 30, 255, 1, '', NULL, 67451),
(99466450, 379037, 2444, 13644, 13727, '0', 0, 0, 0, -1, 1664.9479, -193.8906, 330.9149, 0, 0, 0, 0, 1, 30, 255, 1, '', NULL, 67451),
(99466451, 379037, 2444, 13644, 13727, '0', 0, 0, 0, -1, 1666.2848, -221.0538, 330.1130, 5.0079131, 0, 0, -0.5952978, 0.8035051, 30, 255, 1, '', NULL, 67451),
(99466452, 379037, 2444, 13644, 13727, '0', 0, 0, 0, -1, 1642.3942, -257.6945, 331.6535, 3.4515209, 0, 0, -0.9880171, 0.1543446, 30, 255, 1, '', NULL, 67451),
(99466453, 379037, 2444, 13644, 13727, '0', 0, 0, 0, -1, 1676.8195, -231.3941, 333.0833, 4.8861866, 0, 0, -0.6430693, 0.7658080, 30, 255, 1, '', NULL, 67451),
(99466454, 379037, 2444, 13644, 13727, '0', 0, 0, 0, -1, 1646.0452, -289.4861, 331.8166, 0.4687438, 0, 0, 0.2322321, 0.9726604, 30, 255, 1, '', NULL, 67451),
(99466455, 379037, 2444, 13644, 13727, '0', 0, 0, 0, -1, 1685.8629, -223.7865, 330.8402, 1.7942454, 0, 0, 0.7815351, 0.6238613, 30, 255, 1, '', NULL, 67451),
(99466456, 379037, 2444, 13644, 13727, '0', 0, 0, 0, -1, 1681.1649, -203.0781, 330.4052, 4.9046183, 0, 0, -0.6359844, 0.7717019, 30, 255, 1, '', NULL, 67451);

-- The Skytop Observatory 68796: Celormu 198040 offers gossip option 107284 (Zygor text) and credits Start Race
-- 198049 (the client's kill-credit spell effect for 198049 belongs to this race start). The race itself
-- (Reach Skytop Observatory 198050) is a skyriding course and stays unscripted.
UPDATE `creature_template` SET `npcflag` = `npcflag` | 1, `AIName` = 'SmartAI' WHERE `entry` = 198040;
DELETE FROM `gossip_menu` WHERE `MenuID` = 91448;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES (91448, 68, 0);
DELETE FROM `gossip_menu_option` WHERE `MenuID` = 91448;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionNpc`, `OptionText`, `OptionBroadcastTextID`, `Language`, `Flags`, `ActionMenuID`, `ActionPoiID`, `GossipNpcOptionID`, `BoxCoded`, `BoxMoney`, `BoxText`, `BoxBroadcastTextID`, `SpellID`, `OverrideIconID`, `VerifiedBuild`) VALUES
(91448, 107284, 0, 0, 'I''d like to try the course to Skytop Observatory.', 0, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 0);
DELETE FROM `creature_template_gossip` WHERE `CreatureID` = 198040;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`, `VerifiedBuild`) VALUES (198040, 91448, 0);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 15 AND `SourceGroup` = 91448 AND `SourceEntry` = 0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(15, 91448, 0, 0, 0, 47, 0, 68796, 8, 0, 0, 'Celormu race gossip: 68796 incomplete'),
(15, 91448, 0, 0, 0, 48, 0, 431715, 0, 0, 0, 'Celormu race gossip: Start Race still 0');
DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` = 198040;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(198040, 0, 0, 1, 62, 0, 100, 0, 91448, 0, 0, 0, 0, 33, 198049, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Celormu - On gossip option 107284 selected - Invoker kill credit Start Race 198049'),
(198040, 0, 1, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Celormu - Linked - close gossip');

-- Stay a While 70132: Veritistrasz 194076 had no gossip; its two credits fired on any gossip hello (also before the
-- quest was taken). The Zygor options now give them: 63853 "<Sit and look at the view.>" -> 198729, then
-- 63862 "<You are busy. Get up and leave.>" -> 194434.
UPDATE `creature_template` SET `npcflag` = `npcflag` | 1 WHERE `entry` = 194076;
DELETE FROM `gossip_menu` WHERE `MenuID` = 91449;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES (91449, 68, 0);
DELETE FROM `gossip_menu_option` WHERE `MenuID` = 91449;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionNpc`, `OptionText`, `OptionBroadcastTextID`, `Language`, `Flags`, `ActionMenuID`, `ActionPoiID`, `GossipNpcOptionID`, `BoxCoded`, `BoxMoney`, `BoxText`, `BoxBroadcastTextID`, `SpellID`, `OverrideIconID`, `VerifiedBuild`) VALUES
(91449, 63853, 0, 0, '<Sit and look at the view.>', 0, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 0),
(91449, 63862, 1, 0, '<You are busy. Get up and leave.>', 0, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 0);
DELETE FROM `creature_template_gossip` WHERE `CreatureID` = 194076;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`, `VerifiedBuild`) VALUES (194076, 91449, 0);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 15 AND `SourceGroup` = 91449 AND `SourceEntry` IN (0, 1);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(15, 91449, 0, 0, 0, 47, 0, 70132, 8, 0, 0, 'Veritistrasz sit gossip: 70132 incomplete'),
(15, 91449, 0, 0, 0, 48, 0, 429895, 0, 0, 0, 'Veritistrasz sit gossip: Sit and look at the view still 0'),
(15, 91449, 1, 0, 0, 47, 0, 70132, 8, 0, 0, 'Veritistrasz leave gossip: 70132 incomplete'),
(15, 91449, 1, 0, 0, 48, 0, 429895, 0, 1, 0, 'Veritistrasz leave gossip: Sit and look at the view done'),
(15, 91449, 1, 0, 0, 48, 0, 431875, 0, 0, 0, 'Veritistrasz leave gossip: Listen to the stories still 0');
DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` = 194076 AND `id` IN (0, 1, 4, 5, 101, 107);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(194076, 0, 0, 1, 62, 0, 100, 0, 91449, 0, 0, 0, 0, 33, 198729, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Veritistrasz - On gossip option 63853 selected - Invoker kill credit 198729'),
(194076, 0, 1, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Veritistrasz - Linked - close gossip'),
(194076, 0, 4, 5, 62, 0, 100, 0, 91449, 1, 0, 0, 0, 33, 194434, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Veritistrasz - On gossip option 63862 selected - Invoker kill credit 194434'),
(194076, 0, 5, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Veritistrasz - Linked - close gossip');
