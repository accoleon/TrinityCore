-- Ohn'ir Totem (377190-377192), quest 66848 "Omens on the Wind": three spawns in Ohn'ahran Plains.
-- Each use credits its gameobject objective through the goober quest id and has the user cast the
-- Totem Placed kill-credit spell 374919 (190982); the third totem also has the user cast
-- the ritual spell 374996, whose kill-credit effect credits Ritual Complete (190999). Its effect 1 (dummy, nearby
-- entry) needs a target or the whole cast fails: the Ritual Complete creature at the totems.

DELETE FROM `gameobject` WHERE `guid` IN (99470180, 99470181, 99470182);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99470180, 377190, 2444, -479.697, 1520.47, 338.1, 1, 30, 255, 1),
(99470181, 377191, 2444, -473.635, 1524.26, 338.1, 1, 30, 255, 1),
(99470182, 377192, 2444, -478.182, 1528.81, 338.1, 1, 30, 255, 1);

UPDATE `gameobject_template` SET `AIName`='SmartGameObjectAI' WHERE `entry` IN (377190, 377191, 377192);

DELETE FROM `smart_scripts` WHERE `source_type`=1 AND `entryorguid` IN (377190, 377191, 377192);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(377190, 1, 0, 0, 64, 2, 85, 374919, 2, 7, 'Ohn\'ir Totem - On Report Use - Invoker Cast Totem Placed Kill Credit'),
(377191, 1, 0, 0, 64, 2, 85, 374919, 2, 7, 'Ohn\'ir Totem - On Report Use - Invoker Cast Totem Placed Kill Credit'),
(377192, 1, 0, 1, 64, 2, 85, 374919, 2, 7, 'Ohn\'ir Totem - On Report Use - Invoker Cast Totem Placed Kill Credit'),
(377192, 1, 1, 0, 61, 0, 85, 374996, 2, 7, 'Ohn\'ir Totem - Linked - Invoker Cast Ohn\'ahra Ritual');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry`=374996;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(13, 2, 374996, 0, 0, 31, 0, 3, 190999, 0, '', '[DNT] Ohn''ahra Ritual effect 1 targets [DNT] Kill Credit: Ritual Complete');
