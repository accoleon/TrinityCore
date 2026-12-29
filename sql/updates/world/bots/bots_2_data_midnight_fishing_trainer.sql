-- Melandra teaches Fishing and Midnight Fishing at the Sunbath School, where Valdekar Solaar's "A Fish!" (91271) asks for both.
-- Her place is the guides' map point on the navmesh floor. Menu 11905 holds the "Train me." option (38266) the guides pick.
UPDATE `creature_template` SET `npcflag`=`npcflag`|1|16 WHERE `entry`=247800;

DELETE FROM `creature` WHERE `guid`=99998000;
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99998000, 247800, 0, 5388.35, -4438.33, 52.55, 3.4, 120, 0, 0);

DELETE FROM `creature_template_gossip` WHERE `CreatureID`=247800;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES (247800, 11905);

DELETE FROM `trainer` WHERE `Id`=900053;
INSERT INTO `trainer` (`Id`, `Type`, `Greeting`) VALUES (900053, 2, 'Need training ?');
DELETE FROM `trainer_spell` WHERE `TrainerId`=900053;
INSERT INTO `trainer_spell` (`TrainerId`, `SpellId`) VALUES
(900053, 7620),
(900053, 471008);
DELETE FROM `creature_trainer` WHERE `CreatureID`=247800;
INSERT INTO `creature_trainer` (`CreatureID`, `TrainerID`, `MenuID`, `OptionID`) VALUES (247800, 900053, 11905, 0);
