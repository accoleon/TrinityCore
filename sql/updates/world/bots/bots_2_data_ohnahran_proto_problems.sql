-- Proto Problems (65898): The Black Locus (376121) on the platform above the valley, beside Hypoxicron (186334).
-- Its goober spell 392374 creates item 193601.

DELETE FROM `gameobject` WHERE `guid`=99470229;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99470229, 376121, 2444, 13645, 545.712, 2232.53, 396.327, 4.66908, -0.722252, 0.69163, 300, 255, 1);

-- Taking the locus is what brings Hypoxicron down on the player ("You will be attacked", the addon's tip): he defends himself only,
-- until a player uses the locus. So he is fought at the locus and not beside the Sundered Runebinder on the way up.
-- He is needed by everyone on the quest: his corpse stays 30 s and he is back 30 s later (estimates).
UPDATE `gameobject_template` SET `AIName`='SmartGameObjectAI' WHERE `entry`=376121;

DELETE FROM `smart_scripts` WHERE `source_type`=1 AND `entryorguid`=376121;
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid`=186334;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_param1`, `target_param2`, `comment`) VALUES
(376121, 1, 0, 0, 64, 1, 0, 0, 0, 45, 1, 1, 19, 186334, 60, 'The Black Locus - On used - Set Data 1 1 Hypoxicron'),
(186334, 0, 0, 0, 37, 0, 0, 0, 0, 8, 1, 0, 1, 0, 0, 'Hypoxicron - On AI init - Set defensive'),
(186334, 0, 1, 0, 7, 0, 0, 0, 0, 8, 1, 0, 1, 0, 0, 'Hypoxicron - On evade - Set defensive'),
(186334, 0, 2, 3, 38, 1, 1, 0, 0, 8, 2, 0, 1, 0, 0, 'Hypoxicron - On Data 1 1 set - Set aggressive'),
(186334, 0, 3, 0, 61, 0, 0, 0, 0, 49, 0, 0, 7, 0, 0, 'Hypoxicron - Linked - Attack the player who used the locus'),
(186334, 0, 4, 0, 6, 0, 0, 0, 0, 41, 30000, 30, 1, 0, 0, 'Hypoxicron - On death - Despawn in 30 s, respawn 30 s later'),
(186334, 0, 5, 6, 10, 2, 25, 1000, 1000, 8, 2, 0, 1, 0, 0, 'Hypoxicron - Player who used the locus within 25 yd - Set aggressive'),
(186334, 0, 6, 0, 61, 0, 0, 0, 0, 49, 0, 0, 7, 0, 0, 'Hypoxicron - Linked - Attack that player'),
(186334, 0, 7, 0, 11, 0, 0, 0, 0, 89, 3, 0, 1, 0, 0, 'Hypoxicron - On respawn - Move within 3 yd (estimate), so that he notices a player who stands still'),
(186334, 0, 10000, 0, 0, 5000, 20000, 27000, 30000, 11, 387049, 0, 2, 0, 0, 'Hypoxicron - In combat - Cast Shredding Bite');

-- A player who used the locus while Hypoxicron was dead is attacked when he is back: objective 427653 (the locus) is done, 431697
-- (Hypoxicron slain) is not.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=6 AND `SourceEntry`=186334 AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(22, 6, 186334, 0, 0, 48, 0, 427653, 0, 1, 0, 'Hypoxicron attacks a player who used the Black Locus'),
(22, 6, 186334, 0, 0, 48, 0, 431697, 0, 0, 0, 'Hypoxicron attacks a player who has not slain him');
