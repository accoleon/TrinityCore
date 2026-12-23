-- A clickable geode: the click throws a pickaxe at it, the hit gives the click's kill credit to the clicker,
-- and the geode despawns until it respawns. The credit is on the click spell's own hit, which reaches one
-- geode; the spell it triggers also hits an area. The click is offered while the quest is taken and not complete.

UPDATE `creature_template` SET `npcflag` = 16777216, `AIName` = 'SmartAI' WHERE `entry` = 193671;

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` = 193671;
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES
(193671, 382013, 1, 0);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 18 AND `SourceGroup` = 193671 AND `SourceEntry` = 382013;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(18, 193671, 382013, 0, 0, 47, 0, 69965, 8, 0, 0, 0, 0, '', 'Volcanic Geode spell click: quest taken and not complete');

DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` = 193671;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `Difficulties`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param_string`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `action_param7`, `action_param_string`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_param_string`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(193671, 0, 0, 1, '', 8, 0, 100, 1, 382013, 0, 0, 0, 0, '', 33, 193672, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Volcanic Geode - On pickaxe hit - kill credit to the invoker, once per spawn'),
(193671, 0, 1, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 41, 500, 60, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Volcanic Geode - Linked - despawn and respawn');

DELETE FROM `creature` WHERE `guid` BETWEEN 99871900 AND 99871914;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99871900, 193671, 2444, 13644, 13939, '0', 3589.91, -1295.37, 119.9, 0.41, 60, 0, 0),
(99871901, 193671, 2444, 13644, 13939, '0', 3604.80, -1244.29, 130.7, 2.87, 60, 0, 0),
(99871902, 193671, 2444, 13644, 13939, '0', 3659.08, -1214.76, 147.6, 5.12, 60, 0, 0),
(99871903, 193671, 2444, 13644, 13939, '0', 3578.20, -1160.48, 145.9, 1.33, 60, 0, 0),
(99871904, 193671, 2444, 13644, 13939, '0', 3557.45, -1165.27, 141.6, 3.74, 60, 0, 0),
(99871905, 193671, 2444, 13644, 13939, '0', 3569.69, -1220.34, 123.2, 0.98, 60, 0, 0),
(99871906, 193671, 2444, 13644, 13939, '0', 3426.56, -1335.27, 105.2, 4.56, 60, 0, 0),
(99871907, 193671, 2444, 13644, 13939, '0', 3439.33, -1379.97, 102.6, 2.11, 60, 0, 0),
(99871908, 193671, 2444, 13644, 13939, '0', 3494.67, -1281.80, 104.7, 5.89, 60, 0, 0),
(99871909, 193671, 2444, 13644, 13939, '0', 3515.95, -1321.71, 112.0, 1.77, 60, 0, 0),
(99871910, 193671, 2444, 13644, 13939, '0', 3515.95, -1241.89, 113.4, 3.19, 60, 0, 0),
(99871911, 193671, 2444, 13644, 13939, '0', 3400.49, -1394.33, 104.8, 0.22, 60, 0, 0),
(99871912, 193671, 2444, 13644, 13939, '0', 3378.15, -1424.66, 102.1, 4.98, 60, 0, 0),
(99871913, 193671, 2444, 13644, 13939, '0', 3307.92, -1367.20, 74.0, 2.54, 60, 0, 0),
(99871914, 193671, 2444, 13644, 13939, '0', 3283.44, -1296.17, 91.4, 5.44, 60, 0, 0);
