-- 14401 "Grandma's Cat": Lucius the Cruel 36461 stands immune to players (unit_flags 256, the sniffed
-- state before his scene). LoA-Pandaria's npc_lucius_the_cruel drops UNIT_FLAG_IMMUNE_TO_PC once he has
-- caught Chance and attacks the player; the scene is not ported, so the static Lucius is attackable
-- from the start (derived) and drops the cat (2026_11_03_07).
UPDATE `creature_template` SET `unit_flags`=`unit_flags`&~256 WHERE `entry`=36461;
