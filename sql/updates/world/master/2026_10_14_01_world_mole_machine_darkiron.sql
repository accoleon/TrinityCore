-- item 505: Dark Iron start-map exit. The Mole Machine is the CREATURE 143567 'Mole Machine to Stormwind'
-- (already spawned in Shadowforge City, map 2081, at Zygor's point) - it had no spellclick, so a click did nothing.
-- Spell 288150 'Enter Mole Machine' (teleport to a DB destination + kill credit 148598) is the click spell
-- (inferred from the name/effects; the retail spellclick row is not in the client data).
-- Destination: Stormwind 54.49,17.25 (-8195.65,776.15), facing = the spell's EffectPosFacing 3.348.
-- Supersedes an earlier draft of this file that spawned gameobject 316413 (guid 11800100, duplicate): removed below.
DELETE FROM `gameobject` WHERE `guid` = 11800100 AND `id` = 316413;

UPDATE `creature_template` SET `npcflag` = `npcflag` | 16777216 WHERE `entry` = 143567;

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` = 143567;
INSERT INTO `npc_spellclick_spells` (`npc_entry`,`spell_id`,`cast_flags`,`user_type`) VALUES
(143567,288150,1,0);

DELETE FROM `spell_target_position` WHERE `ID` = 288150;
INSERT INTO `spell_target_position` (`ID`,`EffectIndex`,`MapID`,`PositionX`,`PositionY`,`PositionZ`,`Orientation`,`VerifiedBuild`) VALUES
(288150,0,0,-8195.65,776.15,70.9,3.348,40593);
