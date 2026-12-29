-- The Waking Shores, Shaky Grounds (70414): a Shattering Totem 195560 (item 198980, spell 386198) set down beside a Trapped Cavestone
-- frees it. 386217 credits the totem's summoner with a freed cavestone (195568); the hidden objectives 430532, 430541 and
-- 430542 hold which of the three is free. A freed cavestone is no longer seen by its player.
-- Estimates: the totem's reach (10 yards) and that a freed cavestone leaves at once.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceEntry`=195560 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=32 AND `SourceGroup`=5 AND `SourceEntry` IN (195224, 195566, 195567);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `Comment`) VALUES
(22, 1, 195560, 0, 0, 29, 1, 195224, 10, 0, '', 0, 'Shattering Totem - beside the first cavestone'),
(22, 1, 195560, 0, 0, 47, 0, 70414, 8, 0, '', 0, 'Shattering Totem - Shaky Grounds in progress'),
(22, 1, 195560, 0, 0, 48, 0, 430532, 0, 0, '', 0, 'Shattering Totem - first cavestone still trapped'),
(22, 3, 195560, 0, 0, 29, 1, 195566, 10, 0, '', 0, 'Shattering Totem - beside the second cavestone'),
(22, 3, 195560, 0, 0, 47, 0, 70414, 8, 0, '', 0, 'Shattering Totem - Shaky Grounds in progress'),
(22, 3, 195560, 0, 0, 48, 0, 430541, 0, 0, '', 0, 'Shattering Totem - second cavestone still trapped'),
(22, 5, 195560, 0, 0, 29, 1, 195567, 10, 0, '', 0, 'Shattering Totem - beside the third cavestone'),
(22, 5, 195560, 0, 0, 47, 0, 70414, 8, 0, '', 0, 'Shattering Totem - Shaky Grounds in progress'),
(22, 5, 195560, 0, 0, 48, 0, 430542, 0, 0, '', 0, 'Shattering Totem - third cavestone still trapped'),
(32, 5, 195224, 0, 0, 48, 0, 430532, 0, 1, '', 1, 'First Trapped Cavestone - visible until freed'),
(32, 5, 195566, 0, 0, 48, 0, 430541, 0, 1, '', 1, 'Second Trapped Cavestone - visible until freed'),
(32, 5, 195567, 0, 0, 48, 0, 430542, 0, 1, '', 1, 'Third Trapped Cavestone - visible until freed');

UPDATE `creature_template` SET `faction`=35, `npcflag`=0, `AIName`='' WHERE `entry` IN (195224, 195566, 195567);
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=195560;

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (195224, 195560, 195566, 195567);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(195560, 0, 0, 1, 54, 33, 195224, 0, 7, 'Shattering Totem - Just Summoned - First Cavestone Is Free'),
(195560, 0, 1, 0, 61, 11, 386217, 2, 1, 'Shattering Totem - Linked - Cast Kill Credit'),
(195560, 0, 2, 3, 54, 33, 195566, 0, 7, 'Shattering Totem - Just Summoned - Second Cavestone Is Free'),
(195560, 0, 3, 0, 61, 11, 386217, 2, 1, 'Shattering Totem - Linked - Cast Kill Credit'),
(195560, 0, 4, 5, 54, 33, 195567, 0, 7, 'Shattering Totem - Just Summoned - Third Cavestone Is Free'),
(195560, 0, 5, 0, 61, 11, 386217, 2, 1, 'Shattering Totem - Linked - Cast Kill Credit');
