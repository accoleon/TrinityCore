-- spawns for quest givers/enders the guide routes need, and quest-chain data fixes.
-- 1. GO 203305 Crucible of Nazsharin at the quest_poi turn-in point of 25862 (-7665, 3905), z from creature 346283 (-7665.1, 3903.96, -196.115).
-- 2. Creature 42076 Lady Naz'jar at (-7311, 4431), z from creature 99275111 (-7297.65, 4440.55, -318.367).
-- 3. Creature 52234 Bwemba at the 29133 quest_poi turn-in point (-13603, -124), z 50.71 measured in the slice (.bots teleport + .bots position, vmap ground).
-- 4. Breadcrumbs.
-- 5. 13084 Vandalizing Jotunheim: no forced chain into 13085.

DELETE FROM `creature` WHERE `guid` IN (99307640, 99307641);
INSERT INTO `creature` (`guid`, `id`, `position_x`, `position_y`, `position_z`, `spawntimesecs`, `curHealthPct`) VALUES
(99307640, 42076, -7311, 4431, -318.367, 300, 100),
(99307641, 52234, -13603, -124, 50.71, 300, 100);

DELETE FROM `gameobject` WHERE `guid`=99307640;
INSERT INTO `gameobject` (`guid`, `id`, `position_x`, `position_y`, `position_z`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99307640, 203305, -7665, 3905, -196.115, 1, 120, 255, 1);

DELETE FROM `quest_template_addon` WHERE `ID` IN (12157, 28514);
INSERT INTO `quest_template_addon` (`ID`, `BreadcrumbForQuestId`) VALUES
(12157, 12171),
(28514, 28172);
UPDATE `quest_template_addon` SET `PrevQuestID`=0 WHERE `ID` IN (12171, 28172);
UPDATE `quest_template_addon` SET `NextQuestID`=0, `ExclusiveGroup`=0 WHERE `ID`=13084;
