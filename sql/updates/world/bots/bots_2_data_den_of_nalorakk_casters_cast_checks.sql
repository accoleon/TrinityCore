-- Den of Nalorakk casters start their casts at cast checks 1.215 s apart: SMARTCAST_CAST_CHECKS (0x1000) in action_param2.
-- In stored Mythic Keystone logs a finished, an interrupted and a stopped cast are all followed by a start on that beat.
-- A repeat counts from the start of the cast and ends just before the check the next start falls on.
-- The first Healing Breeze and Arc Lightning wait for a check and often for the lockout of a kicked bolt as well.
-- Events due at the same check are tried in id order: Healing Breeze and Arc Lightning come before the filler bolt.

DELETE FROM `smart_scripts` WHERE `entryorguid`=241872 AND `source_type`=0;
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `id`=0 AND `link`=0 AND `entryorguid` IN (241814, 245145);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(241814, 0, 0, 0, 5000, 15000, 24000, 28000, 11, 1297696, 4096, 1, 'Earthwhisper Tender - In Combat - Cast \'Healing Breeze\' (cast checks)'),
(241872, 0, 0, 0, 5800, 9700, 23400, 27000, 11, 1309919, 4096, 1, 'Frigid Mauler - In Combat - Cast \'Frigid Roar\' (cast checks)'),
(245145, 0, 0, 0, 0, 0, 2300, 2400, 11, 1246847, 4096, 2, 'Bonded Beasttamer - In Combat - Cast \'Shoot\' (cast checks)');
