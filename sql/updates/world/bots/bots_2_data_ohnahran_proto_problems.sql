-- Proto Problems (65898): The Black Locus (376121) on the platform above the valley, beside Hypoxicron (186334).
-- Its goober spell 392374 creates item 193601.

DELETE FROM `gameobject` WHERE `guid`=99470229;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99470229, 376121, 2444, 13645, 545.712, 2232.53, 396.327, 4.66908, -0.722252, 0.69163, 300, 255, 1);

-- Taking the locus is what brings Hypoxicron down on the player ("You will be attacked", the addon's tip): each player who uses it is
-- attacked by a Hypoxicron of his own. A player on the quest does not see the spawned one, who defends himself only, so that nobody
-- fights him beside the Sundered Runebinder on the way up, or waits for his return.
-- Estimates: that he is a personal summon, his place (the spawn's own), and the 5 min he stays out of combat.
UPDATE `gameobject_template` SET `AIName`='SmartGameObjectAI' WHERE `entry`=376121;

DELETE FROM `smart_scripts` WHERE `source_type`=1 AND `entryorguid`=376121;
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (186334, -99032204);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param5`, `target_type`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(376121, 1, 0, 0, 64, 1, 0, 0, 0, 12, 186334, 4, 300000, 7, 8, 544.936, 2220.69, 396.03, 1.5, 'The Black Locus - On used - Summon the player\'s own Hypoxicron to attack him'),
(-99032204, 0, 0, 0, 37, 0, 0, 0, 0, 8, 1, 0, 0, 0, 1, 0, 0, 0, 0, 'Hypoxicron (spawn) - On AI init - Set defensive'),
(-99032204, 0, 1, 0, 0, 5000, 20000, 27000, 30000, 11, 387049, 0, 0, 0, 2, 0, 0, 0, 0, 'Hypoxicron (spawn) - In combat - Cast Shredding Bite'),
(186334, 0, 10000, 0, 0, 5000, 20000, 27000, 30000, 11, 387049, 0, 0, 0, 2, 0, 0, 0, 0, 'Hypoxicron - In combat - Cast Shredding Bite');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceEntry` IN (186334, 376121);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=32 AND `SourceGroup`=5 AND `SourceEntry`=186334;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(22, 1, 376121, 1, 0, 48, 0, 431697, 0, 0, 0, 'The Black Locus - Hypoxicron comes for a player who has not slain him'),
(32, 5, 186334, 0, 0, 47, 0, 65898, 10, 0, 1, 'The spawned Hypoxicron is not seen by a player on quest 65898');
