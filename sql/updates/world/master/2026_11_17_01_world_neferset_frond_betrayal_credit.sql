-- Roadmap item 1049: quest 27922 "Traitors!" (Uldum, giver Prince Nadun 46872). Objective 266759 is creature credit
-- 47466 "Betrayal Credit" ("Neferset Secret uncovered"), delivered by using gameobject 206579 "Neferset Frond".
--
-- 1. The world has no Neferset Frond. Template: goober, Data1 quest 27922, Data10 spell 88525 (forcecast 88510,
--    which summons 47473 "Lost City Intro Betrayal Camera", SummonProperties 3038). One frond at the guide's point
--    (Zygor Uldum (30-70) step 6, world -10965.4,-1380.5) on the terrace above Nadun's camp: the WMO 6223 floor
--    probed there on slice-i1049 with `.bots floors 1 -10965.4 -1380.5` is z 35.53 (the ground under it, z 10.81,
--    is an enclosed pocket the navmesh does not reach); the navmesh polygon there is 15,3#4098 at z 35.7.
--    Facing: toward Siamat 47285 (-10948.5,-1400.0,35.6), the meeting the quest text sends the player to watch.
--    Guid block 99310490 is unused.
-- 2. Nothing grants 47466: the retail cutscene the camera plays is not rebuilt. The camera's SmartAI gives the
--    credit to its summoner (the player who used the frond) when it is summoned, and despawns it.

SET @OGUID := 99310490;

DELETE FROM `gameobject` WHERE `guid` = @OGUID+0;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(@OGUID+0, 206579, 1, 0, 0, '0', 0, 0, 0, -1, -10965.4, -1380.5, 35.53, 5.4266, 0, 0, 0.415370, -0.909653, 120, 255, 1, '', NULL, 0); -- Neferset Frond, at the guide's click point

-- Lost City Intro Betrayal Camera: credit the summoner, then go.
UPDATE `creature_template` SET `AIName` = 'SmartAI', `ScriptName` = '' WHERE `entry` = 47473;
DELETE FROM `smart_scripts` WHERE `entryorguid` = 47473 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `Difficulties`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param_string`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `action_param7`, `action_param_string`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_param_string`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(47473, 0, 0, 1, '', 54, 0, 100, 0, 0, 0, 0, 0, 0, NULL, 33, 47466, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Lost City Intro Betrayal Camera - On Just Summoned - Quest Credit ''Betrayal Credit'' (47466) to the summoner'),
(47473, 0, 1, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, NULL, 41, 3000, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Lost City Intro Betrayal Camera - Linked - Despawn in 3 seconds');
