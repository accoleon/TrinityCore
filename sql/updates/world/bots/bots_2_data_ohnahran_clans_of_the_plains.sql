-- Clans of the Plains (66969): Sansok Khan (191283) at the Maruukai report point, his gossip and the clan quiz.
-- The spawn sits in phase 0 (its sniffed phase has no phase_area row here).
-- "I am ready." opens the first question not yet answered (the hidden per-question objectives); each correct
-- answer credits [DNT] Kill Credit: Answer Correct (195575) and its question's hidden credit, a wrong answer asks
-- the question again. Correct answers: Teerai (56515), Ohn'ir (56537), Nokhud (56549), Shikaar (56554).
-- The greeting text is the default gossip text (the sniffed text is not in the data).
-- "I am ready." while 66969 is incomplete.
-- Each "I am ready." row sends the first question whose hidden objective is still 0.

DELETE FROM `conditions` WHERE (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`) IN ((15, 29253, 0), (22, 2, 191283), (22, 3, 191283), (22, 4, 191283), (22, 5, 191283));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(15, 29253, 0, 0, 0, 47, 0, 66969, 8, 0, '', 'Sansok Khan - show "I am ready." while Clans of the Plains is incomplete'),
(22, 2, 191283, 0, 0, 48, 0, 430544, 0, 0, '', 'Sansok Khan - question 1 not answered'),
(22, 3, 191283, 0, 0, 48, 0, 430544, 0, 1, '', 'Sansok Khan - question 1 answered'),
(22, 3, 191283, 0, 0, 48, 0, 430545, 0, 0, '', 'Sansok Khan - question 2 not answered'),
(22, 4, 191283, 0, 0, 48, 0, 430545, 0, 1, '', 'Sansok Khan - question 2 answered'),
(22, 4, 191283, 0, 0, 48, 0, 430546, 0, 0, '', 'Sansok Khan - question 3 not answered'),
(22, 5, 191283, 0, 0, 48, 0, 430546, 0, 1, '', 'Sansok Khan - question 3 answered'),
(22, 5, 191283, 0, 0, 48, 0, 430547, 0, 0, '', 'Sansok Khan - question 4 not answered');

DELETE FROM `creature` WHERE `guid`=99467474;
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`) VALUES
(99467474, 191283, 2444, -573.161, 2167.56, 435.46, 3.91013);

UPDATE `creature_template` SET `faction`=35, `npcflag`=3, `AIName`='SmartAI' WHERE `entry`=191283;

DELETE FROM `creature_template_gossip` WHERE `CreatureID`=191283;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(191283, 29253);

DELETE FROM `gossip_menu` WHERE `MenuID`=29253;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(29253, 16777215);

DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (29253, 29254, 29260, 29261, 29263);
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`, `OptionBroadcastTextID`, `ActionMenuID`) VALUES
(29253, 56528, 0, 'I am ready.', 35320, 29254),
(29254, 56515, 0, 'Clan Teerai', 0, 29260),
(29254, 0, 1, 'Clan Nokhud', 0, 29254),
(29254, 0, 2, 'Clan Shikaar', 0, 29254),
(29254, 0, 3, 'Clan Ohn\'ir', 0, 29254),
(29260, 0, 0, 'Clan Teerai', 0, 29260),
(29260, 0, 1, 'Clan Nokhud', 0, 29260),
(29260, 0, 2, 'Clan Shikaar', 0, 29260),
(29260, 56537, 3, 'Clan Ohn\'ir', 0, 29261),
(29261, 0, 0, 'Clan Teerai', 0, 29261),
(29261, 56549, 1, 'Clan Nokhud', 0, 29263),
(29261, 0, 2, 'Clan Shikaar', 0, 29261),
(29261, 0, 3, 'Clan Ohn\'ir', 0, 29261),
(29263, 0, 0, 'Clan Teerai', 0, 29263),
(29263, 0, 1, 'Clan Nokhud', 0, 29263),
(29263, 56554, 2, 'Clan Shikaar', 0, 0),
(29263, 0, 3, 'Clan Ohn\'ir', 0, 29263);

DELETE FROM `smart_scripts` WHERE `entryorguid`=191283 AND `source_type`=0 AND (`id`, `link`) IN ((1, 0), (2, 0), (3, 0), (4, 0), (5, 6), (6, 0), (7, 8), (8, 0), (9, 10), (10, 0), (11, 12), (12, 13), (13, 0));
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(191283, 0, 1, 0, 62, 29253, 0, 98, 29254, 7, 'Sansok Khan - On gossip option select - Send question 1 (Clan Teerai)'),
(191283, 0, 2, 0, 62, 29253, 0, 98, 29260, 7, 'Sansok Khan - On gossip option select - Send question 2 (Clan Ohn\'ir)'),
(191283, 0, 3, 0, 62, 29253, 0, 98, 29261, 7, 'Sansok Khan - On gossip option select - Send question 3 (Clan Nokhud)'),
(191283, 0, 4, 0, 62, 29253, 0, 98, 29263, 7, 'Sansok Khan - On gossip option select - Send question 4 (Clan Shikaar)'),
(191283, 0, 5, 6, 62, 29254, 0, 33, 195575, 7, 'Sansok Khan - On gossip option select - Quest credit answer correct'),
(191283, 0, 6, 0, 61, 0, 0, 33, 195574, 7, 'Sansok Khan - Linked - Quest credit question 1'),
(191283, 0, 7, 8, 62, 29260, 3, 33, 195575, 7, 'Sansok Khan - On gossip option select - Quest credit answer correct'),
(191283, 0, 8, 0, 61, 0, 0, 33, 195572, 7, 'Sansok Khan - Linked - Quest credit question 2'),
(191283, 0, 9, 10, 62, 29261, 1, 33, 195575, 7, 'Sansok Khan - On gossip option select - Quest credit answer correct'),
(191283, 0, 10, 0, 61, 0, 0, 33, 195573, 7, 'Sansok Khan - Linked - Quest credit question 3'),
(191283, 0, 11, 12, 62, 29263, 2, 33, 195575, 7, 'Sansok Khan - On gossip option select - Quest credit answer correct'),
(191283, 0, 12, 13, 61, 0, 0, 33, 195571, 7, 'Sansok Khan - Linked - Quest credit question 4'),
(191283, 0, 13, 0, 61, 0, 0, 72, 0, 7, 'Sansok Khan - Linked - Close gossip');
