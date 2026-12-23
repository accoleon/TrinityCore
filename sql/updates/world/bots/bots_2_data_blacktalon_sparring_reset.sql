-- Sharp Practice (66078): a Blacktalon (187187, 187189) beaten in a spar evaded and stayed at 10-15% health. Challenged again
-- there it yielded before anyone had tapped it, so the spar credited nobody. The beaten Blacktalon now offers no further
-- spar, leaves after 3 s and is back at full health 30 s later.

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND (`entryorguid`, `id`, `link`) IN ((187187, 25, 27), (187187, 27, 28), (187187, 28, 0), (187189, 25, 27), (187189, 27, 28), (187189, 28, 0));
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(187187, 0, 25, 27, 61, 24, 0, 0, 1, 'Blacktalon Avenger - Linked - Evade'),
(187187, 0, 27, 28, 61, 83, 1, 0, 1, 'Blacktalon Avenger - Linked - Remove the gossip flag'),
(187187, 0, 28, 0, 61, 41, 3000, 30, 1, 'Blacktalon Avenger - Linked - Despawn in 3 s, respawn 30 s later'),
(187189, 0, 25, 27, 61, 24, 0, 0, 1, 'Blacktalon Assassin - Linked - Evade'),
(187189, 0, 27, 28, 61, 83, 1, 0, 1, 'Blacktalon Assassin - Linked - Remove the gossip flag'),
(187189, 0, 28, 0, 61, 41, 3000, 30, 1, 'Blacktalon Assassin - Linked - Despawn in 3 s, respawn 30 s later');
