-- Quest 66104 "Forensic Ecology": the two gorloc corpses are spell-clicked (retail casts "Dissecting..."), the
-- Viscera-Covered Shells goober (objective 2) stands on the dissection table beside them.
-- npc_spellclick_spells cast_flags 1 = NPC_CLICK_CAST_CASTER_CLICKER: caster = the clicker, target = the corpse.
SET @OGUID := 99031934;

-- 16777216 = UNIT_NPC_FLAG_SPELLCLICK
UPDATE `creature_template` SET `npcflag` = `npcflag` | 16777216 WHERE `entry` IN (187882, 187883);

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (187882, 187883);
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES
(187882, 372484, 1, 0),
(187883, 370752, 1, 0);

DELETE FROM `gameobject` WHERE `guid` = @OGUID;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(@OGUID, 376482, 2444, 0, 0, '0', 0, 0, 0, -1, 3124.40, -1293.80, 7.60, 0, 0, 0, 0, 1, 30, 255, 1, '', NULL, 0);

-- The quest has a starter (Ecologist Iskha 186410) and no ender row: the turn-in is Iskha's.
DELETE FROM `creature_questender` WHERE `id` = 186410 AND `quest` = 66104;
INSERT INTO `creature_questender` (`id`, `quest`) VALUES (186410, 66104);
