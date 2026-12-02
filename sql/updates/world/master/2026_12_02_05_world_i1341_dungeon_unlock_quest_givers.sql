-- Item 1341: the Midnight dungeon unlock quest givers. The Normal difficulty of each dungeon opens on the player
-- being on its unlock quest (ModifierTreeType 84, MapDifficultyXCondition), and no giver had a creature row, an
-- npcflag or a creature_queststarter row. Quests: 93850 Windrunner Spire, 90822 Murder Row, 91958 Den of Nalorakk,
-- 93575 Maisara Caverns, 93651 The Blinding Vale, 86543 Magisters' Terrace. No PrevQuestID gate is set.
-- Positions: Wowhead uiMap percentages converted through UiMapAssignment; z = the map ground height at x/y
-- (.go xyz without z); every point is unphased (PhaseId 0, PhaseGroup 0). creature guids 99401600..99401608.
DELETE FROM `creature` WHERE `guid` BETWEEN 99401600 AND 99401608;
INSERT INTO `creature`
(`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`,
 `terrainSwapMap`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`,
 `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curHealthPct`, `MovementType`,
 `npcflag`, `unit_flags`, `unit_flags2`, `unit_flags3`, `ScriptName`, `StringId`, `VerifiedBuild`)
SELECT v.g, v.id, v.m, 0, 0, '0', 0, 0, 0, -1, 0, 0, v.x, v.y, v.z, 0,
       300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 69497
FROM (SELECT 99401600 AS g, 256875 AS id, 0 AS m, 5205.69 AS x, -3198.43 AS y, 156.27 AS z
      UNION ALL SELECT 99401601, 245297, 0, 9288.37, -4239.03, 4.69
      UNION ALL SELECT 99401602, 244446, 0, 8627.97, -4920.95, 18.71
      UNION ALL SELECT 99401603, 240215, 0, 3598.27, -6648.87, 331.87
      UNION ALL SELECT 99401604, 244521, 0, 6241.50, -7579.67, 139.84
      UNION ALL SELECT 99401605, 255822, 0, 8491.40, -4359.70, -7.40
      UNION ALL SELECT 99401606, 255828, 2694, -148.31, -267.87, 988.14
      UNION ALL SELECT 99401607, 235386, 0, 8459.59, -4603.84, 18.82
      UNION ALL SELECT 99401608, 235405, 0, 8547.52, -4323.22, -5.04) v;

UPDATE `creature_template` SET `npcflag` = `npcflag` | 2
WHERE `entry` IN (256875, 245297, 244446, 240215, 244521, 255822, 255828, 235386, 235405);

DELETE FROM `creature_queststarter` WHERE (`id`, `quest`) IN
 ((256875, 93850), (245297, 90822), (240215, 91958), (244521, 93575), (255822, 93651), (255828, 93651), (235386, 86543));
INSERT INTO `creature_queststarter` (`id`, `quest`, `VerifiedBuild`) VALUES
(256875, 93850, 69497),
(245297, 90822, 69497),
(240215, 91958, 69497),
(244521, 93575, 69497),
(255822, 93651, 69497),
(255828, 93651, 69497),
(235386, 86543, 69497);

DELETE FROM `creature_questender` WHERE (`id`, `quest`) IN
 ((256875, 93850), (244446, 90822), (240215, 91958), (244521, 93575), (255822, 93651), (255828, 93651), (235405, 86543));
INSERT INTO `creature_questender` (`id`, `quest`, `VerifiedBuild`) VALUES
(256875, 93850, 69497),
(244446, 90822, 69497),
(240215, 91958, 69497),
(244521, 93575, 69497),
(255822, 93651, 69497),
(255828, 93651, 69497),
(235405, 86543, 69497);
-- Re-applying this file leaves the same rows (DELETE-then-INSERT, npcflag OR).
