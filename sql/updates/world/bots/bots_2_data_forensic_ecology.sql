-- Quest 66104 "Forensic Ecology": the two gorloc corpses are spell-clicked (retail casts "Dissecting..."), the
-- Viscera-Covered Shells goober (objective 2) stands on the dissection table beside them.
-- npc_spellclick_spells cast_flags 1 = NPC_CLICK_CAST_CASTER_CLICKER: caster = the clicker, target = the corpse.
-- 16777216 = UNIT_NPC_FLAG_SPELLCLICK
-- The quest has a starter (Ecologist Iskha 186410) and no ender row: the turn-in is Iskha's.

DELETE FROM `creature_questender` WHERE `id`=186410 AND `quest`=66104;
INSERT INTO `creature_questender` (`id`, `quest`) VALUES
(186410, 66104);

DELETE FROM `gameobject` WHERE `guid`=99031934;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99031934, 376482, 2444, 3124.4, -1293.8, 7.6, 1, 30, 255, 1);

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (187882, 187883);
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`) VALUES
(187882, 372484, 1),
(187883, 370752, 1);
