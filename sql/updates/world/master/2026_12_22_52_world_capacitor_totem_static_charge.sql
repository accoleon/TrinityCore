-- Capacitor Totem 61245 casts its own spell, Static Charge 118905 (two seconds of cast time, then a stun around the totem), once it
-- stands. Its script row cast another spell ten seconds after a fight's start, longer than the totem lives, and the totem never stunned.
DELETE FROM `smart_scripts` WHERE `entryorguid` = 61245 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `Difficulties`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `target_type`, `comment`) VALUES
(61245, 0, 0, 0, '', 11, 0, 100, 0, 0, 0, 0, 0, 0, 11, 118905, 0, 0, 1, 'Capacitor Totem - On Respawn - Cast ''Static Charge''');
