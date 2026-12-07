-- Ways of Seeing (66500): the four Lingering Images of Camp Antonidas. Each image is a questgiver gameobject (type 2)
-- whose gossip menu (Data3) offers "Close your eyes and listen."; picking it gives the image's Kill Credit:
--   376767 Mosaic   menu 28077, GossipOptionID 54980 -> 189980 (Kill Credit: Lingering Image A)
--   376971 Tower    menu 28081, GossipOptionID 55182 -> 190018 (Kill Credit: Lingering Image B)
--   376972 Workshop menu 28082, GossipOptionID 55183 -> 190020 (Kill Credit: Lingering Image C)
--   376974 Pavilion menu 28083, GossipOptionID 55184 -> 190021 (Kill Credit: Lingering Image D)
-- Spawns are LoreWalker's; its second 376767 at the Tower stands on its 376971 and is not ported (Zygor and
-- Wowhead place the Mosaic at 47.7,40.0, the 376767 spawn at -3827,295). The option is offered while the
-- image's objective is still at 0. The retail option also plays a music cue, which this data does not carry.

DELETE FROM `gameobject` WHERE `guid` BETWEEN 99475460 AND 99475463;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(99475460, 376767, 2444, 0, 0, '0', 0, 0, 0, -1, -3827.17, 295.126, 647.739, 5.54783, 0, 0, -0.359448, 0.933165, 300, 255, 1, '', NULL, 0),
(99475461, 376971, 2444, 0, 0, '0', 0, 0, 0, -1, -3857.31, 361.676, 663.185, 4.52288, 0, 0, -0.770835, 0.637035, 300, 255, 1, '', NULL, 0),
(99475462, 376972, 2444, 0, 0, '0', 0, 0, 0, -1, -3901.31, 482.659, 653.949, 2.15491, 0, 0, -0.880755, -0.473573, 300, 255, 1, '', NULL, 0),
(99475463, 376974, 2444, 0, 0, '0', 0, 0, 0, -1, -3728.37, 483.883, 645.862, 3.29453, 0, 0, -0.997078, 0.0763933, 300, 255, 1, '', NULL, 0);

DELETE FROM `gossip_menu` WHERE `MenuID` IN (28077, 28081, 28082, 28083);
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES
(28077, 68, 0),
(28081, 68, 0),
(28082, 68, 0),
(28083, 68, 0);

DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (28077, 28081, 28082, 28083);
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionNpc`, `OptionText`, `OptionBroadcastTextID`, `Language`, `Flags`, `ActionMenuID`, `ActionPoiID`, `GossipNpcOptionID`, `BoxCoded`, `BoxMoney`, `BoxText`, `BoxBroadcastTextID`, `SpellID`, `OverrideIconID`, `VerifiedBuild`) VALUES
(28077, 54980, 0, 0, 'Close your eyes and listen.', 0, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 0),
(28081, 55182, 0, 0, 'Close your eyes and listen.', 0, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 0),
(28082, 55183, 0, 0, 'Close your eyes and listen.', 0, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 0),
(28083, 55184, 0, 0, 'Close your eyes and listen.', 0, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 0);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 15 AND `SourceGroup` IN (28077, 28081, 28082, 28083);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(15, 28077, 0, 0, 0, 48, 0, 427113, 0, 0, '', 0, 0, 0, '', 'Lingering Image (Mosaic) - show option while objective Mosaic Investigated is at 0'),
(15, 28081, 0, 0, 0, 48, 0, 427481, 0, 0, '', 0, 0, 0, '', 'Lingering Image (Tower) - show option while objective Tower Investigated is at 0'),
(15, 28082, 0, 0, 0, 48, 0, 427482, 0, 0, '', 0, 0, 0, '', 'Lingering Image (Workshop) - show option while objective Workshop Investigated is at 0'),
(15, 28083, 0, 0, 0, 48, 0, 427483, 0, 0, '', 0, 0, 0, '', 'Lingering Image (Pavilion) - show option while objective Pavilion Investigated is at 0');

UPDATE `gameobject_template` SET `AIName` = 'SmartGameObjectAI', `ScriptName` = '' WHERE `entry` IN (376767, 376971, 376972, 376974);

DELETE FROM `smart_scripts` WHERE `source_type` = 1 AND `entryorguid` IN (376767, 376971, 376972, 376974);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `Difficulties`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param_string`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `action_param7`, `action_param_string`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_param_string`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(376767, 1, 0, 1, '', 62, 0, 100, 0, 28077, 0, 0, 0, 0, '', 33, 189980, 0, 0, 0, 0, 0, 0, '', 7, 0, 0, 0, 0, '', 0, 0, 0, 0, 'Lingering Image (Mosaic) - On gossip option 0 selected - Invoker: Kill credit Lingering Image A'),
(376767, 1, 1, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 72, 0, 0, 0, 0, 0, 0, 0, '', 7, 0, 0, 0, 0, '', 0, 0, 0, 0, 'Lingering Image (Mosaic) - Linked - Invoker: Close gossip'),
(376971, 1, 0, 1, '', 62, 0, 100, 0, 28081, 0, 0, 0, 0, '', 33, 190018, 0, 0, 0, 0, 0, 0, '', 7, 0, 0, 0, 0, '', 0, 0, 0, 0, 'Lingering Image (Tower) - On gossip option 0 selected - Invoker: Kill credit Lingering Image B'),
(376971, 1, 1, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 72, 0, 0, 0, 0, 0, 0, 0, '', 7, 0, 0, 0, 0, '', 0, 0, 0, 0, 'Lingering Image (Tower) - Linked - Invoker: Close gossip'),
(376972, 1, 0, 1, '', 62, 0, 100, 0, 28082, 0, 0, 0, 0, '', 33, 190020, 0, 0, 0, 0, 0, 0, '', 7, 0, 0, 0, 0, '', 0, 0, 0, 0, 'Lingering Image (Workshop) - On gossip option 0 selected - Invoker: Kill credit Lingering Image C'),
(376972, 1, 1, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 72, 0, 0, 0, 0, 0, 0, 0, '', 7, 0, 0, 0, 0, '', 0, 0, 0, 0, 'Lingering Image (Workshop) - Linked - Invoker: Close gossip'),
(376974, 1, 0, 1, '', 62, 0, 100, 0, 28083, 0, 0, 0, 0, '', 33, 190021, 0, 0, 0, 0, 0, 0, '', 7, 0, 0, 0, 0, '', 0, 0, 0, 0, 'Lingering Image (Pavilion) - On gossip option 0 selected - Invoker: Kill credit Lingering Image D'),
(376974, 1, 1, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 72, 0, 0, 0, 0, 0, 0, 0, '', 7, 0, 0, 0, 0, '', 0, 0, 0, 0, 'Lingering Image (Pavilion) - Linked - Invoker: Close gossip');
