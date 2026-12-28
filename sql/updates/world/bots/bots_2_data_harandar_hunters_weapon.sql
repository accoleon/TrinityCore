-- A Hunter's Weapon (92884): the player adds the bone and then the tail spore to Al'yaat's anvil. A click casts the
-- object's key spell, which gives the hidden credit; the object's script counts the part and Al'yaat says what comes next.
-- Each part lies on the anvil only for a player whose turn it is.

DELETE FROM `creature` WHERE `guid`=99861004;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99861004, 251990, 2694, 15355, -135.5, -1719.5, 1067.18, 5.3, 300, 0, 0);

UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=253433;
UPDATE `gameobject_template` SET `AIName`='SmartGameObjectAI' WHERE `entry` IN (584534, 602755);

DELETE FROM `gameobject` WHERE `guid` IN (99861010, 99861011);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99861010, 584534, 2694, 15355, -133.2, -1722.6, 1066.79, 0, 0, 1, 60, 255, 1),
(99861011, 602755, 2694, 15355, -131.7, -1722.6, 1066.77, 0, 0, 1, 60, 255, 1);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry` IN (1261721, 1266399);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=32 AND `SourceGroup`=8 AND `SourceEntry` IN (584534, 602755);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ConditionStringValue1`, `Comment`) VALUES
(13, 2, 1261721, 0, 0, 31, 0, 3, 251990, 0, 0, '', 'Add to Anvil - destination at Al\'yaat'),
(13, 2, 1266399, 0, 0, 31, 0, 3, 251990, 0, 0, '', 'Add to Anvil - destination at Al\'yaat'),
(32, 8, 584534, 0, 0, 48, 0, 465756, 0, 0, 0, '', 'Chloroceros Bone on the anvil - visible until it is added'),
(32, 8, 602755, 0, 0, 48, 0, 465756, 0, 1, 0, '', 'Sporeglider\'s Tail Spore on the anvil - visible once the bone is added'),
(32, 8, 602755, 0, 0, 48, 0, 465784, 0, 0, 0, '', 'Sporeglider\'s Tail Spore on the anvil - visible until it is used');

DELETE FROM `creature_text` WHERE `CreatureID` IN (251990, 253433);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Probability`, `BroadcastTextId`, `comment`) VALUES
(251990, 0, 0, 'We will start with $n adding the bone, and Ketan adding the fang.', 12, 100, 302850, 'Al\'yaat'),
(251990, 1, 0, 'Now add the sporebat\'s tail, while Ketan adds the lasher\'s vines to bind it all together.', 12, 100, 302917, 'Al\'yaat'),
(251990, 2, 0, 'A masterpiece Ka\'dani weapon. Not even Akazi will deny it.', 12, 100, 302853, 'Al\'yaat'),
(253433, 0, 0, 'It is a beautiful weapon, Al\'yaat. $n, as my mentor it is up to you to bring the spear to Elder Akazi. I will meet you there.', 12, 100, 302825, 'Ketan');

DELETE FROM `smart_scripts` WHERE `entryorguid` IN (251990, 253433) AND `source_type`=0;
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (584534, 602755) AND `source_type`=1;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_flags`, `event_param1`, `event_param2`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `target_type`, `target_param1`, `target_param2`, `comment`) VALUES
(253433, 0, 0, 0, 19, 0, 92884, 0, 1, 0, 0, 0, 19, 251990, 30, 'Ketan - On quest A Hunter\'s Weapon accepted - Al\'yaat says the first step'),
(584534, 1, 0, 1, 8, 0, 1261721, 0, 33, 255855, 0, 0, 7, 0, 0, 'Chloroceros Bone - On spell hit Add to Anvil - Credit the bone'),
(584534, 1, 1, 0, 61, 0, 0, 0, 1, 1, 0, 0, 19, 251990, 30, 'Chloroceros Bone - On link - Al\'yaat says the second step'),
(602755, 1, 0, 1, 8, 0, 1266399, 0, 33, 255856, 0, 0, 7, 0, 0, 'Sporeglider\'s Tail Spore - On spell hit Add to Anvil - Credit the tail spore'),
(602755, 1, 1, 2, 61, 0, 0, 0, 1, 2, 0, 0, 19, 251990, 30, 'Sporeglider\'s Tail Spore - On link - Al\'yaat says the spear is done'),
(602755, 1, 2, 0, 61, 0, 0, 0, 67, 1, 5000, 5000, 1, 0, 0, 'Sporeglider\'s Tail Spore - On link - Start timed event 1'),
(602755, 1, 3, 0, 59, 0, 1, 0, 1, 0, 0, 0, 19, 253433, 30, 'Sporeglider\'s Tail Spore - On timed event 1 - Ketan says to bring the spear to Akazi');
