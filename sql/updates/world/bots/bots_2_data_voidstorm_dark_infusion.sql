-- Dark Infusion (92510): the creatures that attack during Leona's ritual. Her gossip option (bots_2_data_midnight_quest_talks.sql) brings a
-- Rabid Consumptor and Furion for the player who picks it; the Consumptor's death brings a Fervent Harrower. Furion's kill completes the
-- ritual (KillCredit1 253409, KillCredit2 253359) and ends the attack. The option stays while the quest is in progress, so a lost fight can be started again.
-- The Void Portal (584523) credits Follow Leona (253407) by the spell its own use spell names (1258982), and its use spell 1258994 takes the
-- player to Howling Ridge, where Magister Umbric (235698, his row in bots_2_data_midnight_quest_talks.sql) credits the return (253580).
-- Estimates: that the attackers of the waves are these two entries, one per wave, that Furion comes with the first, and the landing point,
-- which no data gives: 31 yd from Umbric.

UPDATE `creature_template` SET `faction`=14, `BaseAttackTime`=2000 WHERE `entry` IN (253401, 253403, 253404);
UPDATE `creature_template_difficulty` SET `ContentTuningID`=3321 WHERE `Entry` IN (253401, 253403, 253404) AND `DifficultyID`=0;

UPDATE `creature_template` SET `AIName`='' WHERE `entry`=253403;
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (253401);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (253401, 253403);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `target_type`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(253401, 0, 0, 0, 6, 0, 0, 0, 0, 0, 0, 12, 253403, 4, 60000, 0, 4, 7, 0, 0, 0, 0, 'Rabid Consumptor - On death - Fervent Harrower attacks the killer');

UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=253404;
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid`=253404;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `action_type`, `target_type`, `target_param1`, `target_param2`, `comment`) VALUES
(253404, 0, 0, 0, 6, 41, 11, 253401, 60, 'Furion - On death - The Rabid Consumptor despawns'),
(253404, 0, 1, 0, 6, 41, 11, 253403, 60, 'Furion - On death - The Fervent Harrower despawns');

DELETE FROM `spell_target_position` WHERE `ID`=1258994;
INSERT INTO `spell_target_position` (`ID`, `EffectIndex`, `OrderIndex`, `MapID`, `PositionX`, `PositionY`, `PositionZ`, `Orientation`) VALUES
(1258994, 0, 0, 2771, 905, -520, -126.97, 0.58);

UPDATE `gameobject_template` SET `AIName`='SmartGameObjectAI' WHERE `entry`=584523;
DELETE FROM `smart_scripts` WHERE `source_type`=1 AND `entryorguid`=584523;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `target_type`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(584523, 1, 0, 0, 64, 0, 1, 0, 0, 0, 0, 134, 1258982, 2, 0, 0, 0, 7, 0, 0, 0, 0, 'Void Portal - On use - Credit 253407');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=584523 AND `SourceId`=1;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=31 AND `SourceEntry`=235698 AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ConditionStringValue1`, `Comment`) VALUES
(22, 1, 584523, 1, 0, 47, 0, 92510, 8, 0, 0, '', 'Void Portal - credits while Dark Infusion is in progress'),
(22, 1, 584523, 1, 0, 48, 0, 465738, 0, 1, 0, '', 'Void Portal - credits once the ritual is complete'),
(22, 31, 235698, 0, 0, 47, 0, 92510, 8, 0, 0, '', 'Magister Umbric - credits the return while Dark Infusion is in progress'),
(22, 31, 235698, 0, 0, 48, 0, 465765, 0, 1, 0, '', 'Magister Umbric - credits the return once Leona was followed'),
(22, 31, 235698, 0, 0, 48, 0, 465929, 0, 0, 0, '', 'Magister Umbric - credits the return until it is done');
