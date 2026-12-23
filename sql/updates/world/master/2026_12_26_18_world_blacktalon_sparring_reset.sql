-- Sharp Practice (66078): a Blacktalon (187187, 187189) beaten in a spar evaded and stayed at 10-15% health. Challenged again
-- there it yielded before anyone had tapped it, so the spar credited nobody. The beaten Blacktalon now offers no further
-- spar, leaves after 3 s and is back at full health 30 s later.
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (187187,187189) AND `source_type`=0 AND `id` IN (25,27,28);
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`event_param5`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`action_param4`,`action_param5`,`action_param6`,`target_type`,`target_param1`,`target_param2`,`target_param3`,`target_param4`,`target_x`,`target_y`,`target_z`,`target_o`,`comment`) VALUES
(187187,0,25,27,61,0,100,0,0,0,0,0,0,24,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,'Blacktalon Avenger - Linked - Evade'),
(187187,0,27,28,61,0,100,0,0,0,0,0,0,83,1,0,0,0,0,0,1,0,0,0,0,0,0,0,0,'Blacktalon Avenger - Linked - Remove the gossip flag'),
(187187,0,28,0,61,0,100,0,0,0,0,0,0,41,3000,30,0,0,0,0,1,0,0,0,0,0,0,0,0,'Blacktalon Avenger - Linked - Despawn in 3 s, respawn 30 s later'),
(187189,0,25,27,61,0,100,0,0,0,0,0,0,24,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,'Blacktalon Assassin - Linked - Evade'),
(187189,0,27,28,61,0,100,0,0,0,0,0,0,83,1,0,0,0,0,0,1,0,0,0,0,0,0,0,0,'Blacktalon Assassin - Linked - Remove the gossip flag'),
(187189,0,28,0,61,0,100,0,0,0,0,0,0,41,3000,30,0,0,0,0,1,0,0,0,0,0,0,0,0,'Blacktalon Assassin - Linked - Despawn in 3 s, respawn 30 s later');
