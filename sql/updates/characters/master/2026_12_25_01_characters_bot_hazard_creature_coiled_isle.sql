-- Prey on the Coiled Isle: the ground a hunted player must leave.
DELETE FROM `bot_hazard_creature_reach` WHERE `entry` IN (190699, 261732);
INSERT INTO `bot_hazard_creature_reach` (`entry`,`reach`,`still_only`,`from_centre`,`comment`) VALUES
(190699,3.5,1,1,'Lava Pool of Ral''kala: Fire Barrage 1287796 on a player whose centre is within 5 yd of its own (npc_ralkala LavaRange): 3.5 yd and the player''s combat reach 1.5'),
(261732,3,1,0,'Toxic Snare: 1286728 on the hunted player within 3 yd (npc_coiled_isle_toxic_snare TriggerRange), 1.5 s after it lands');
