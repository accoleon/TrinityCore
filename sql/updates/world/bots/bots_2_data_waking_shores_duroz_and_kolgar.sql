-- Quest 70239: the credit entry 194889 "Walk with Duroz and Kolgar" has no template in the data, and without one a kill
-- credit is refused. Its name is chosen. The credit is given by Bathoras 194805's option 106935, in the file that owns his menu
-- 29106; the walk itself with the two orcs is not reproduced.

DELETE FROM `creature_template` WHERE `entry` IN (194889);
INSERT INTO `creature_template` (`entry`, `name`, `faction`, `speed_walk`, `speed_run`, `unit_class`, `type`) VALUES
(194889, 'Kill Credit: Walk with Duroz and Kolgar', 35, 1, 1.14286, 1, 10);

DELETE FROM `creature_template_model` WHERE `CreatureID` IN (194889);
INSERT INTO `creature_template_model` (`CreatureID`, `Idx`, `CreatureDisplayID`, `DisplayScale`, `Probability`) VALUES
(194889, 0, 11686, 1, 1);
