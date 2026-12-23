-- Wind Totem (377129-377131), quest 65901 "Sneaking Out": one spawn per entry in Ohn'ahran Plains.
-- Each use credits its own gameobject objective through the goober quest id and credits
-- Wind totems placed (190651) to the user.

DELETE FROM `gameobject` WHERE `guid` IN (99471511, 99471512, 99471513);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99471511, 377129, 2444, -2432.4, 2527.19, 622.883, 4.99972, -0.598583, 0.801061, 30, 255, 1),
(99471512, 377130, 2444, -2432.91, 2478.43, 626.208, 4.87406, -0.647701, 0.761895, 30, 255, 1),
(99471513, 377131, 2444, -2388.25, 2505.63, 622.333, 0.0396387, -0.0198185, -0.999804, 30, 255, 1);

UPDATE `gameobject_template` SET `AIName`='SmartGameObjectAI' WHERE `entry` IN (377129, 377130, 377131);

DELETE FROM `smart_scripts` WHERE `source_type`=1 AND `entryorguid` IN (377129, 377130, 377131);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(377129, 1, 0, 0, 64, 2, 33, 190651, 7, 'Wind Totem - On Report Use - Invoker Kill Credit Wind totems placed'),
(377130, 1, 0, 0, 64, 2, 33, 190651, 7, 'Wind Totem - On Report Use - Invoker Kill Credit Wind totems placed'),
(377131, 1, 0, 0, 64, 2, 33, 190651, 7, 'Wind Totem - On Report Use - Invoker Kill Credit Wind totems placed');
