-- The Ossified Rock of Prey: Something for Astalor: a use credits the investigation and the hidden relic credit.

DELETE FROM `gameobject_template` WHERE `entry`=9121378;
INSERT INTO `gameobject_template` (`entry`, `type`, `displayId`, `name`, `size`, `AIName`) VALUES
(9121378, 10, 39278, 'Ossified Rock', 0.6, 'SmartGameObjectAI');

DELETE FROM `smart_scripts` WHERE `entryorguid`=9121378 AND `source_type`=1;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(9121378, 1, 0, 1, 64, 33, 265318, 7, 'Ossified Rock - On Gossip Hello - Quest Credit \'Mysterious rock investigated\''),
(9121378, 1, 1, 0, 61, 33, 265323, 7, 'Ossified Rock - On Link - Quest Credit \'ossified relic stealth credit\'');
