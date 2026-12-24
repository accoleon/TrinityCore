-- Harandar: Skyglass Scavenging. The skyglass piles and the loose shards in the cave, the clicks and buttons on them,
-- and the creatures that attack while Kuri gathers a pile.

-- The loose shards are clicked, the piles offer Kuri's button, Kuri gathers.
UPDATE `creature_template` SET `ScriptName` = 'npc_harandar_displaced_skyshards' WHERE `entry` = 242742;
UPDATE `creature_template` SET `ScriptName` = 'npc_harandar_skyglass_kuri' WHERE `entry` = 242746;
UPDATE `creature_template` SET `ScriptName` = 'npc_harandar_stray_skyshards', `npcflag` = 16777216 WHERE `entry` = 242831;

-- The attackers.
UPDATE `creature_template` SET `faction` = 14 WHERE `entry` IN (242773, 242785, 242787, 242794);
UPDATE `creature_template_difficulty` SET `ContentTuningID` = 3087 WHERE `Entry` IN (242773, 242785, 242787, 242794) AND `DifficultyID` = 0;

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` = 242831;
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES
(242831, 1231508, 3, 0);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 18 AND `SourceGroup` = 242831;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionValue1`, `Comment`) VALUES
(18, 242831, 1231508, 0, 9, 90470, 'Stray Skyshards - clicked while Skyglass Scavenging is incomplete');

-- The button summons Kuri near the player: the effect needs a position row, and one out of the spell's reach puts her
-- at a random point of the summon radius around the caster.
DELETE FROM `spell_target_position` WHERE `ID` IN (1231371, 1231459, 1231462, 1231465) AND `EffectIndex` = 0;
INSERT INTO `spell_target_position` (`ID`, `EffectIndex`, `OrderIndex`, `MapID`, `PositionX`, `PositionY`, `PositionZ`) VALUES
(1231371, 0, 0, 2694, 1218.9, -1753.5, 1125.4),
(1231459, 0, 0, 2694, 1208, -1791, 1111.9),
(1231462, 0, 0, 2694, 1094, -1832, 1096.8),
(1231465, 0, 0, 2694, 1085.4, -1846.5, 1114.2);

DELETE FROM `creature` WHERE `guid` BETWEEN 99911001 AND 99911015;
INSERT INTO `creature` (`guid`, `id`, `map`, `spawnDifficulties`, `PhaseId`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`, `StringId`) VALUES
(99911001, 242742, 2694, '0', 0, 0, 1218.9, -1753.5, 1125.4, 0, 60, 0, 0, 'SkyglassPileRootbat'),
(99911002, 242742, 2694, '0', 0, 0, 1208, -1791, 1111.9, 0, 60, 0, 0, 'SkyglassPileRootmuck'),
(99911003, 242742, 2694, '0', 0, 0, 1094, -1832, 1096.8, 0, 60, 0, 0, 'SkyglassPileEnmity'),
(99911004, 242742, 2694, '0', 0, 0, 1085.4, -1846.5, 1114.2, 0, 60, 0, 0, 'SkyglassPileLashroom'),
(99911005, 242831, 2694, '0', 0, 0, 1200.99, -1787, 1111.6, 0, 60, 0, 0, NULL),
(99911006, 242831, 2694, '0', 0, 0, 1180.3, -1785.49, 1105, 0, 60, 0, 0, NULL),
(99911007, 242831, 2694, '0', 0, 0, 1159.1, -1806.69, 1097.2, 0, 60, 0, 0, NULL),
(99911008, 242831, 2694, '0', 0, 0, 1160.11, -1822.59, 1097.3, 0, 60, 0, 0, NULL),
(99911009, 242831, 2694, '0', 0, 0, 1144.96, -1826.38, 1096.8, 0, 60, 0, 0, NULL),
(99911010, 242831, 2694, '0', 0, 0, 1135.37, -1848.34, 1097, 0, 60, 0, 0, NULL),
(99911011, 242831, 2694, '0', 0, 0, 1124.27, -1827.14, 1096.6, 0, 60, 0, 0, NULL),
(99911012, 242831, 2694, '0', 0, 0, 1105.08, -1807.45, 1113.8, 0, 60, 0, 0, NULL),
(99911013, 242831, 2694, '0', 0, 0, 1090.95, -1808.21, 1113.7, 0, 60, 0, 0, NULL),
(99911014, 242831, 2694, '0', 0, 0, 1083.38, -1816.54, 1113.7, 0, 60, 0, 0, NULL),
(99911015, 242831, 2694, '0', 0, 0, 1110.64, -1842.28, 1114.4, 0, 60, 0, 0, NULL);
