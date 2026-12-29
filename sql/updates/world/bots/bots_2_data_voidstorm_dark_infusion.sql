-- Dark Infusion (92510): the creatures that attack during Leona's ritual. Her gossip option (bots_2_data_midnight_quest_talks.sql) brings a
-- Rabid Consumptor for the player who picks it; its death brings a Fervent Harrower and that one's death Furion, whose kill completes the
-- ritual (KillCredit1 253409, KillCredit2 253359). The option stays while the quest is in progress, so a lost fight can be started again.
-- Estimates: that the attackers of the waves are these two entries, one per wave.

UPDATE `creature_template` SET `faction`=14, `BaseAttackTime`=2000 WHERE `entry` IN (253401, 253403, 253404);
UPDATE `creature_template_difficulty` SET `ContentTuningID`=3321 WHERE `Entry` IN (253401, 253403, 253404) AND `DifficultyID`=0;

UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (253401, 253403);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (253401, 253403);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `target_type`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(253401, 0, 0, 0, 6, 0, 0, 0, 0, 0, 0, 12, 253403, 4, 60000, 0, 4, 7, 0, 0, 0, 0, 'Rabid Consumptor - On death - Fervent Harrower attacks the killer'),
(253403, 0, 0, 0, 6, 0, 0, 0, 0, 0, 0, 12, 253404, 4, 60000, 0, 4, 7, 0, 0, 0, 0, 'Fervent Harrower - On death - Furion attacks the killer');
