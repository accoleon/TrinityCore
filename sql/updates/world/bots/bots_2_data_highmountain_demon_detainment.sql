-- Demon Detainment (39774): the three escaped demons are weakened so that Apprentice Rosalyn can trap them. They stood as
-- friendly creatures nobody could fight. They now fight back, cannot fall below 10% health, and at 20% give the credit of
-- being detained to everyone who fought them, then leave for 30 s. Rosalyn's soul chamber is not shown.

UPDATE `creature_template` SET `faction`=14, `BaseAttackTime`=2000, `AIName`='SmartAI' WHERE `entry` IN (97181, 97183, 97184);

DELETE FROM `creature_template_difficulty` WHERE `Entry` IN (97183, 97184);
INSERT INTO `creature_template_difficulty` (`Entry`, `DifficultyID`, `ContentTuningID`, `HealthScalingExpansion`, `HealthModifier`, `CreatureDifficultyID`, `TypeFlags`, `LootID`) VALUES
(97183, 0, 333, 6, 2, 97682, 2147483720, 0),
(97184, 0, 333, 6, 2, 97683, 2147483720, 97184);
UPDATE `creature_template_difficulty` SET `ContentTuningID`=333 WHERE `Entry`=97181 AND `DifficultyID`=0;

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (97181, 97183, 97184);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(97181, 0, 0, 0, 4, 0, 0, 0, 42, 0, 10, 1, 'Ezerak - On Aggro - Set Invincibility At 10% Health'),
(97181, 0, 1, 2, 2, 20, 1000, 1000, 33, 97156, 0, 1, 'Ezerak - At 20% Health - Quest Credit \'Demon Detainment\' To The Tap List'),
(97181, 0, 2, 0, 61, 0, 0, 0, 41, 1, 30, 1, 'Ezerak - Linked - Despawn, Respawn In 30 s'),
(97183, 0, 0, 0, 4, 0, 0, 0, 42, 0, 10, 1, 'Xorias - On Aggro - Set Invincibility At 10% Health'),
(97183, 0, 1, 2, 2, 20, 1000, 1000, 33, 97747, 0, 1, 'Xorias - At 20% Health - Quest Credit \'Demon Detainment\' To The Tap List'),
(97183, 0, 2, 0, 61, 0, 0, 0, 41, 1, 30, 1, 'Xorias - Linked - Despawn, Respawn In 30 s'),
(97184, 0, 0, 0, 4, 0, 0, 0, 42, 0, 10, 1, 'Lozar - On Aggro - Set Invincibility At 10% Health'),
(97184, 0, 1, 2, 2, 20, 1000, 1000, 33, 97746, 0, 1, 'Lozar - At 20% Health - Quest Credit \'Demon Detainment\' To The Tap List'),
(97184, 0, 2, 0, 61, 0, 0, 0, 41, 1, 30, 1, 'Lozar - Linked - Despawn, Respawn In 30 s');
