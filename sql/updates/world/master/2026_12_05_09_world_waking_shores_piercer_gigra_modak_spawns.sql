-- No Time For Heroes 65957 (The Waking Shores): its kill objectives Piercer Gigra 186511 and Modak Flamespit 186509 have
-- no spawn, and both templates carry the friendly faction 35, so the objectives cannot be credited.
-- Positions: wowhead's map points (Waking Shores 35.5,68.5 and 35.5,60.5) as the guide's step points; z is the collision
-- surface there (Piercer Gigra on the roof of the Qalashi building beside the Arbalest 186687).
-- Faction 3295 is the hostile Qalashi faction of Olphis the Molten 181875, the quest's third objective.
-- Ids: creature guids 99467461-99467462 (above the slice DB's max creature guid 99467009 and every guid in sql/updates).

UPDATE `creature_template` SET `faction` = 3295 WHERE `entry` IN (186511, 186509);

DELETE FROM `creature` WHERE `guid` BETWEEN 99467461 AND 99467462;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curHealthPct`, `MovementType`, `npcflag`, `unit_flags`, `unit_flags2`, `unit_flags3`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(99467461, 186511, 2444, 0, 0, '0', 0, 0, 0, -1, 0, 0, 1727.08, 1825.3, 126.3, 2.16, 60, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99467462, 186509, 2444, 0, 0, '0', 0, 0, 0, -1, 0, 0, 2141.04, 1807.74, 136.02, 3.14, 60, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0);
