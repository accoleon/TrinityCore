-- A Worthy Forge (86832): the Borrowed Portal in the Burning Steppes. Its spell 1247373 leads to Silvermoon and names the
-- credit spell 1257787 on effect 340, which the core does not run: the script casts it. The landing spot beside Alonsus
-- Faol is an estimate.

DELETE FROM `gameobject` WHERE `guid` IN (99412010);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99412010, 565959, 0, -8054, -1623, 133.6, 0, 0, 1, 120, 255, 1);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=32 AND `SourceGroup`=8 AND `SourceEntry`=565959;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `Comment`) VALUES
(32, 8, 565959, 0, 47, 86832, 8, 0, 'Borrowed Portal to Silvermoon visible while A Worthy Forge is in progress');

DELETE FROM `spell_target_position` WHERE `ID`=1247373;
INSERT INTO `spell_target_position` (`ID`, `EffectIndex`, `OrderIndex`, `MapID`, `PositionX`, `PositionY`, `PositionZ`, `Orientation`) VALUES
(1247373, 0, 0, 0, 8545.5, -4616.5, 33.78, 5.5);

UPDATE `gameobject_template` SET `AIName`='SmartGameObjectAI' WHERE `entry`=565959;
DELETE FROM `smart_scripts` WHERE `source_type`=1 AND `entryorguid` IN (565959);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_param1`, `target_param2`, `comment`) VALUES
(565959, 1, 0, 0, 64, 0, 0, 85, 1257787, 2, 7, 0, 0, 'Borrowed Portal - On Use - Invoker Casts Credit Portal Taken To Silvermoon');
