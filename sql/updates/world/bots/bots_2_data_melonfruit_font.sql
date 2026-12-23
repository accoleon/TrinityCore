-- quest 14193 / 14360 "Nothing a Couple of Melons Won't Fix". Melonfruit (48106) casts 67402, which needs
-- the spell focus 1624 (gameobject_template 195441 "Cup of Elune", no spawn), has a DUMMY effect on a nearby entry
-- (no condition) and nothing reacting on Cup of Elune Bunny 35381.
-- the spell focus object, at the quest giver font (195438 guid 201683)
-- the spell's target is the bunny
-- the bunny credits the quest objective on the hit

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=1 AND `SourceEntry`=67402;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(13, 1, 67402, 0, 0, 31, 0, 3, 35381, 0, '', 'Melonfruit - target Cup of Elune Bunny');

UPDATE `creature_template` SET `unit_flags2`=2048, `AIName`='SmartAI' WHERE `entry`=35381;

DELETE FROM `gameobject` WHERE `guid`=1021001;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(1021001, 195441, 1, -90.0278, 771.561, 132.892, 1, 120, 255, 1);

DELETE FROM `smart_scripts` WHERE `entryorguid`=35381 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `action_type`, `action_param1`, `action_param_string`, `target_type`, `target_param_string`, `comment`) VALUES
(35381, 0, 0, 0, 8, 67402, 33, 35381, '', 7, '', 'Cup of Elune Bunny - On Spell Hit Melonfruit - Quest Credit');
