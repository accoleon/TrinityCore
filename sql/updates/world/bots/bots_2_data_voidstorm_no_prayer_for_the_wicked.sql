-- No Prayer for the Wicked (86565): the fragments are placed on the Grafting Metal beside Lothraxion, Sinewshredder is
-- killed, and the domanaar's Stellar Vortex leads back to The Ingress, beside Lothraxion.
-- Points: quest_poi_points; z of the metal from the navmesh. Estimates: the height of the vortex, that the vortex is seen only
-- once Sinewshredder is dead, the orientations.

DELETE FROM `gameobject` WHERE `guid` BETWEEN 99863050 AND 99863051;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99863050, 532503, 2771, 2196.5, 2012.7, -87.13, 0, 0, 1, 10, 255, 1),
(99863051, 504677, 2771, 2188.3, 2117.5, -54, 0, 0, 1, 10, 255, 1);

UPDATE `gameobject_template` SET `AIName`='SmartGameObjectAI' WHERE `entry` IN (504677, 532503);

DELETE FROM `spell_target_position` WHERE `ID`=1233371;
INSERT INTO `spell_target_position` (`ID`, `EffectIndex`, `OrderIndex`, `MapID`, `PositionX`, `PositionY`, `PositionZ`, `Orientation`) VALUES
(1233371, 1, 0, 2771, 1649.2, 1206, 28.43, 4.2);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=32 AND `SourceGroup`=8 AND `SourceEntry` IN (504677, 532503);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ConditionStringValue1`, `Comment`) VALUES
(32, 8, 532503, 0, 0, 48, 0, 461332, 0, 0, 0, '', 'Grafting Metal - visible until the fragments are modified'),
(32, 8, 504677, 0, 0, 48, 0, 456982, 0, 1, 0, '', 'Stellar Vortex - visible once Sinewshredder is dead');

DELETE FROM `smart_scripts` WHERE `source_type`=1 AND `entryorguid` IN (504677, 532503);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_flags`, `event_param1`, `event_param2`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `target_type`, `target_param1`, `target_param2`, `comment`) VALUES
(532503, 1, 0, 0, 64, 0, 0, 0, 0, 33, 243730, 0, 0, 7, 0, 0, 'Grafting Metal - On use - Credit the modified fragments'),
(504677, 1, 0, 0, 64, 0, 0, 0, 0, 33, 243789, 0, 0, 7, 0, 0, 'Stellar Vortex - On use - Credit the pursuit');
