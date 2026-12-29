-- Strung Along (91148) and Bury Me Not (91149), Slayer's Rise, Voidstorm.
-- 91148: Knight Anais (246035) rides off once she has given the quest (253573); Callum Ashvow (252809) is found by coming
-- to Knight Anais (253523) at the quest's own point for it.
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (246035, 253523, 253339);
UPDATE `creature_template` SET `npcflag`=`npcflag`|1 WHERE `entry`=253339;

-- 91149: the Void Portal (577802) at the guide's point carries its user to Callum Ashvow's chamber, which no walk reaches.
-- Estimates: the arrival point, 18 yards from Callum inside the quest's area, and Imperia's (253339) place beside him.
DELETE FROM `gameobject` WHERE `guid`=99936025;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99936025, 577802, 2771, 2745.9, -32, -208.36, 1.1, 0.522687, 0.852525, 5, 255, 1);

DELETE FROM `spell_target_position` WHERE `ID`=1256846;
INSERT INTO `spell_target_position` (`ID`, `EffectIndex`, `OrderIndex`, `MapID`, `PositionX`, `PositionY`, `PositionZ`, `Orientation`) VALUES
(1256846, 0, 0, 2771, 3184, 66, -117.7, 0.8);

DELETE FROM `creature` WHERE `guid`=99988010;
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99988010, 253339, 2771, 3200, 82, -117.6, 3.9, 30);

-- Imperia is destroyed by a click once Callum is defeated, and the click carries the player back to Knight Anais: the
-- chamber has no way out on foot.
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (246035, 253523, 253339);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `target_type`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(246035, 0, 0, 0, 19, 91148, 0, 0, 0, 0, 33, 253573, 7, 0, 0, 0, 0, 'Knight Anais - On quest 91148 taken - Credit Anais rides off'),
(246035, 0, 1, 0, 10, 2, 20, 0, 0, 1, 33, 253573, 7, 0, 0, 0, 0, 'Knight Anais - OOC LOS player 20 yd - Credit Anais rides off (quest 91148 already held)'),
(253523, 0, 0, 0, 10, 2, 20, 0, 0, 1, 33, 252809, 7, 0, 0, 0, 0, 'Knight Anais - OOC LOS player 20 yd - Credit Callum Ashvow found (quest 91148)'),
(253339, 0, 0, 1, 64, 0, 0, 0, 0, 0, 33, 253575, 7, 0, 0, 0, 0, 'Imperia - On click - Credit Imperia destroyed (quest 91149)'),
(253339, 0, 1, 0, 61, 0, 0, 0, 0, 0, 62, 2771, 7, 2759, -20, -207.9, 5.8, 'Imperia - On link - Carry the player back to Knight Anais');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND ((`SourceGroup`=1 AND `SourceEntry` IN (253523, 253339)) OR (`SourceGroup`=2 AND `SourceEntry`=246035));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(22, 2, 246035, 0, 0, 9, 0, 91148, 0, 0, '', 'Knight Anais - LOS credit only while quest 91148 is taken'),
(22, 1, 253523, 0, 0, 9, 0, 91148, 0, 0, '', 'Knight Anais - LOS credit only while quest 91148 is taken'),
(22, 1, 253339, 0, 0, 48, 0, 462308, 0, 1, '', 'Imperia - click only once Callum Ashvow is defeated (quest 91149)');
