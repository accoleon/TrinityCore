-- 583 "Welcome to the Jungle" is open to both factions; 26340 "The Hunt" (Horde-only) is a breadcrumb into it,
-- not its prerequisite.
UPDATE `quest_template_addon` SET `PrevQuestID` = 0 WHERE `ID` = 583;
DELETE FROM `quest_template_addon` WHERE `ID` = 26340;
INSERT INTO `quest_template_addon` (`ID`, `BreadcrumbForQuestId`) VALUES (26340, 583);
