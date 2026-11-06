-- item 526: Stormwind -> Shadowforge City Mole Machine (return trip of 143567, item 505's
-- 2026_10_14_01_world_mole_machine_darkiron.sql). The CREATURE 144181 'Mole Machine to Shadowforge City'
-- (spawned in Stormwind, phase_area 1519) had no spellclick, so a click did nothing.
-- Spell 281586 'Enter Mole Machine' (effect 0 = 252 teleport to a DB destination, EffectPosFacing 2.330) is the
-- click spell (inferred from the name/effects; the retail spellclick row is not in the client data).
-- Destination: Shadowforge City 61.44,24.35 (1703.5,453.1); z = the floor a bot stood on there in the slice.
-- The template flag also makes the two map 1642 spawns of 144181 clickable (ungated, like 143567).
UPDATE `creature_template` SET `npcflag` = `npcflag` | 16777216 WHERE `entry` = 144181;

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` = 144181;
INSERT INTO `npc_spellclick_spells` (`npc_entry`,`spell_id`,`cast_flags`,`user_type`) VALUES
(144181,281586,1,0);

DELETE FROM `spell_target_position` WHERE `ID` = 281586;
INSERT INTO `spell_target_position` (`ID`,`EffectIndex`,`MapID`,`PositionX`,`PositionY`,`PositionZ`,`Orientation`,`VerifiedBuild`) VALUES
(281586,0,2081,1703.5,453.1,201.7,2.330,40593);
