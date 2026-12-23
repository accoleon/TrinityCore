-- Competing Company (65895): the four clues and their "Clue found" credit (191078).
-- Clue found is credited by quest_competing_company when a clue item enters the quest's progress.
-- Remains of Keskahz (376113) holds the Recruitment Roster (198078).

DELETE FROM `gameobject` WHERE `guid`=99470228;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99470228, 376113, 2444, 481.514, 2146.3, 382.684, 6.20759, -0.0377862, 0.999286, 300, 255, 1);

DELETE FROM `gameobject_loot_template` WHERE `Entry`=376113;
INSERT INTO `gameobject_loot_template` (`Entry`, `ItemType`, `Item`, `QuestRequired`, `Comment`) VALUES
(376113, 0, 198078, 1, 'Remains of Keskahz - Recruitment Roster');

UPDATE `gameobject_template` SET `Data1`=376113 WHERE `entry`=376113;

DELETE FROM `quest_template_addon` WHERE `ID`=65895;
INSERT INTO `quest_template_addon` (`ID`, `ScriptName`) VALUES
(65895, 'quest_competing_company');
