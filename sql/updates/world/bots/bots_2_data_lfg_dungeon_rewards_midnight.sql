-- Midnight random Dungeon Finder rewards (LFGDungeons 2746/2747/2748/3226)

DELETE FROM `lfg_dungeon_rewards` WHERE `dungeonId` IN (2746, 2747, 2748, 3226);
INSERT INTO `lfg_dungeon_rewards` (`dungeonId`, `maxLevel`, `firstQuestId`, `otherQuestId`) VALUES
(2746, 90, 94808, 94809),
(2747, 90, 94811, 94812),
(2748, 90, 94811, 94812),
(3226, 90, 94811, 94812);

DELETE FROM `quest_template_addon` WHERE `ID` IN (94808, 94809, 94811, 94812);
INSERT INTO `quest_template_addon` (`ID`, `SpecialFlags`) VALUES
(94808, 9),
(94809, 1),
(94811, 9),
(94812, 1);
