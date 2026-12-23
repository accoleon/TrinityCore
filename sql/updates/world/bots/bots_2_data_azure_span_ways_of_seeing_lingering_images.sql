-- Ways of Seeing (66500): the four Lingering Images of Camp Antonidas. Each image is a questgiver gameobject (type 2)
-- whose gossip menu (Data3) offers "Close your eyes and listen."; picking it gives the image's Kill Credit:
-- 376767 Mosaic menu 28077, GossipOptionID 54980 -> 189980 (Kill Credit: Lingering Image A)
-- 376971 Tower menu 28081, GossipOptionID 55182 -> 190018 (Kill Credit: Lingering Image B)
-- 376972 Workshop menu 28082, GossipOptionID 55183 -> 190020 (Kill Credit: Lingering Image C)
-- 376974 Pavilion menu 28083, GossipOptionID 55184 -> 190021 (Kill Credit: Lingering Image D)
-- Spawns are LoreWalker's; its second 376767 at the Tower stands on its 376971 and is not ported (Zygor and
-- Wowhead place the Mosaic at 47.7,40.0, the 376767 spawn at -3827,295). The option is offered while the
-- image's objective is still at 0. The retail option also plays a music cue, which this data does not carry.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceEntry`=0 AND `SourceGroup` IN (28077, 28081, 28082, 28083);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(15, 28077, 0, 0, 0, 48, 0, 427113, 0, 0, '', 'Lingering Image (Mosaic) - show option while objective Mosaic Investigated is at 0'),
(15, 28081, 0, 0, 0, 48, 0, 427481, 0, 0, '', 'Lingering Image (Tower) - show option while objective Tower Investigated is at 0'),
(15, 28082, 0, 0, 0, 48, 0, 427482, 0, 0, '', 'Lingering Image (Workshop) - show option while objective Workshop Investigated is at 0'),
(15, 28083, 0, 0, 0, 48, 0, 427483, 0, 0, '', 'Lingering Image (Pavilion) - show option while objective Pavilion Investigated is at 0');

DELETE FROM `gameobject` WHERE `guid` IN (99475460, 99475461, 99475462, 99475463);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99475460, 376767, 2444, -3827.17, 295.126, 647.739, 5.54783, -0.359448, 0.933165, 300, 255, 1),
(99475461, 376971, 2444, -3857.31, 361.676, 663.185, 4.52288, -0.770835, 0.637035, 300, 255, 1),
(99475462, 376972, 2444, -3901.31, 482.659, 653.949, 2.15491, -0.880755, -0.473573, 300, 255, 1),
(99475463, 376974, 2444, -3728.37, 483.883, 645.862, 3.29453, -0.997078, 0.0763933, 300, 255, 1);

UPDATE `gameobject_template` SET `AIName`='SmartGameObjectAI' WHERE `entry` IN (376767, 376971, 376972, 376974);

DELETE FROM `gossip_menu` WHERE `MenuID` IN (28077, 28081, 28082, 28083);
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(28077, 68),
(28081, 68),
(28082, 68),
(28083, 68);

DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (28077, 28081, 28082, 28083);
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`) VALUES
(28077, 54980, 0, 'Close your eyes and listen.'),
(28081, 55182, 0, 'Close your eyes and listen.'),
(28082, 55183, 0, 'Close your eyes and listen.'),
(28083, 55184, 0, 'Close your eyes and listen.');

DELETE FROM `smart_scripts` WHERE `source_type`=1 AND `entryorguid` IN (376767, 376971, 376972, 376974);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `action_type`, `action_param1`, `action_param_string`, `target_type`, `target_param_string`, `comment`) VALUES
(376767, 1, 0, 1, 62, 28077, 33, 189980, '', 7, '', 'Lingering Image (Mosaic) - On gossip option 0 selected - Invoker: Kill credit Lingering Image A'),
(376767, 1, 1, 0, 61, 0, 72, 0, '', 7, '', 'Lingering Image (Mosaic) - Linked - Invoker: Close gossip'),
(376971, 1, 0, 1, 62, 28081, 33, 190018, '', 7, '', 'Lingering Image (Tower) - On gossip option 0 selected - Invoker: Kill credit Lingering Image B'),
(376971, 1, 1, 0, 61, 0, 72, 0, '', 7, '', 'Lingering Image (Tower) - Linked - Invoker: Close gossip'),
(376972, 1, 0, 1, 62, 28082, 33, 190020, '', 7, '', 'Lingering Image (Workshop) - On gossip option 0 selected - Invoker: Kill credit Lingering Image C'),
(376972, 1, 1, 0, 61, 0, 72, 0, '', 7, '', 'Lingering Image (Workshop) - Linked - Invoker: Close gossip'),
(376974, 1, 0, 1, 62, 28083, 33, 190021, '', 7, '', 'Lingering Image (Pavilion) - On gossip option 0 selected - Invoker: Kill credit Lingering Image D'),
(376974, 1, 1, 0, 61, 0, 72, 0, '', 7, '', 'Lingering Image (Pavilion) - Linked - Invoker: Close gossip');
