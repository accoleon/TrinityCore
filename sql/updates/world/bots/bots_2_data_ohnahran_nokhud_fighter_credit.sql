-- Hostile Nokhud Fighter (8200004) gives kill credit for quest 66021 objective creature 187297.

DELETE FROM `creature_template` WHERE `entry`=8200004;
INSERT INTO `creature_template` (`entry`, `KillCredit1`, `KillCredit2`, `name`, `femaleName`, `IconName`, `faction`, `unit_class`, `type`, `VerifiedBuild`) VALUES
(8200004, 195329, 187297, 'Nokhud Fighter', '', 'speak', 16, 1, 7, 47187);
