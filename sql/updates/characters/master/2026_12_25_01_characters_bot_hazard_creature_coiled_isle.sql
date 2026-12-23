-- Prey on the Coiled Isle: the ground a player in the fight with Ral'kala must leave.
DELETE FROM `bot_hazard_creature_reach` WHERE `entry` IN (190699, 261732);
INSERT INTO `bot_hazard_creature_reach` (`entry`,`reach`,`still_only`,`from_centre`,`comment`) VALUES
(190699,3.5,1,1,'Lava Pool of Ral''kala: Fire Barrage 1287796 on a player whose centre is within 5 yd of its own (npc_ralkala LavaRange): 3.5 yd and the player''s combat reach 1.5');
