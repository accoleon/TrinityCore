-- Quest 66337 Stormbreaker (Ohn'ahran Plains): Gerithus 195136 (objective 430338 'Speak to Gerithus') and Merithra 188150 (the ender).
-- Gerithus: the spawn beside Koroleth's camp, the gossip flag and the SmartAI gossip-hello kill credit the objective needs.
-- Spawn and script from LoreWalkerTDB1215 (creature guid 40143431, smart_scripts 195136 event 64 -> action 33);
-- its waypoint/spellclick rows (events 73, 61, 40) are not ported: nothing here starts them.
-- Merithra 188150, the quest's ender (creature_questender), had no spawn: LoreWalkerTDB1215 guid 40143432's position,
-- in phase 0 (its PhaseId 46876 is not in Phase.db2).

-- Spawn
DELETE FROM `creature` WHERE `guid` IN (99467477, 99467478);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `MovementType`, `VerifiedBuild`) VALUES
(99467477, 195136, 2444, 0, 0, '0', 0, 0, 0, -1, 0, 0, -575.946, 5119.84, -0.087294, 1.71197, 300, 0, 0, 0, 0),
(99467478, 188150, 2444, 0, 0, '0', 0, 0, 0, -1, 0, 0, -1020.73, 4886.88, 1.12237, 4.83346, 300, 0, 0, 0, 0);

-- Gossip flag: the gossip hello is what credits 'Speak to Gerithus'
UPDATE `creature_template` SET `npcflag` = `npcflag` | 1 WHERE `entry` = 195136;
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` = 195136 AND `AIName` = '' AND `ScriptName` = '';

-- On gossip hello: kill credit 195136 to the invoker
DELETE FROM `smart_scripts` WHERE `entryorguid` = 195136 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `Difficulties`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param_string`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `action_param7`, `action_param_string`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_param_string`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(195136, 0, 0, 0, '', 64, 0, 100, 0, 0, 0, 0, 0, 0, '', 33, 195136, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Gerithus - On gossip hello - Quest credit ''Speak to Gerithus'' (66337)');
