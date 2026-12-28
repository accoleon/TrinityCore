-- Dreamcatcher (42750): three totems stand at their kill credit creatures. Using a totem casts Siphoning (215749) on the
-- credit creature beside it, whose script gives the credit. The totems' places are their creatures' own.

UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (108684, 108712, 108713);

DELETE FROM `gameobject` WHERE `guid` IN (99572001, 99572002, 99572003);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `spawnDifficulties`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99572001, 251271, 1220, '0', 1957.6, 6342.2, 59.7, 0, 0.0, 1.0, 30, 255, 1),
(99572002, 251272, 1220, '0', 1985.2, 6505.2, 64.9, 0, 0.0, 1.0, 30, 255, 1),
(99572003, 251273, 1220, '0', 1999.9, 6242.5, 32.4, 0, 0.0, 1.0, 30, 255, 1);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry`=215749;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `Comment`) VALUES
(13, 1, 215749, 0, 0, 31, 0, 3, 108684, 0, 'Siphoning targets Fearfeather Totem'),
(13, 1, 215749, 0, 1, 31, 0, 3, 108712, 0, 'Siphoning targets Shriektalon Totem'),
(13, 1, 215749, 0, 2, 31, 0, 3, 108713, 0, 'Siphoning targets Reaverbeak Totem');

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (108684, 108712, 108713);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_param1`, `target_param2`, `comment`) VALUES
(108684, 0, 0, 0, 8, 215749, 0, 0, 0, 0, 33, 108684, 0, 7, 0, 0, 'Fearfeather Totem - On hit by Siphoning - Quest credit \'Dreamcatcher\''),
(108712, 0, 0, 0, 8, 215749, 0, 0, 0, 0, 33, 108712, 0, 7, 0, 0, 'Shriektalon Totem - On hit by Siphoning - Quest credit \'Dreamcatcher\''),
(108713, 0, 0, 0, 8, 215749, 0, 0, 0, 0, 33, 108713, 0, 7, 0, 0, 'Reaverbeak Totem - On hit by Siphoning - Quest credit \'Dreamcatcher\'');
