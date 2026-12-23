-- Capacitor Totem 61245 casts its own spell, Static Charge 118905 (two seconds of cast time, then a stun around the totem), once it
-- stands. Its script row cast another spell ten seconds after a fight's start, longer than the totem lives, and the totem never stunned.

DELETE FROM `smart_scripts` WHERE `entryorguid`=61245 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(61245, 0, 0, 0, 11, 11, 118905, 1, 'Capacitor Totem - On Respawn - Cast \'Static Charge\'');
