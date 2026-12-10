-- A quest-phased second spawn of the Reliquary envoy, her gossip menu, and the SmartAI row that credits the quest's check-in objective on the option
DELETE FROM `phase_area` WHERE `AreaId` = 15969 AND `PhaseId` = 45585;
INSERT INTO `phase_area` (`AreaId`, `PhaseId`, `Comment`) VALUES
(15969, 45585, 'Visible while the check-in quest is taken or complete');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 26 AND `SourceGroup` = 45585 AND `SourceEntry` = 15969;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(26, 45585, 15969, 0, 1, 47, 0, 86736, 10, 0, '', 0, 0, 0, '', 'Phase while the follow-up quest is taken or complete'),
(26, 45585, 15969, 0, 2, 47, 0, 86735, 10, 0, '', 0, 0, 0, '', 'Phase while the check-in quest is taken or complete');

DELETE FROM `creature` WHERE `guid` = 99816701;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curHealthPct`, `MovementType`, `npcflag`, `unit_flags`, `unit_flags2`, `unit_flags3`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(99816701, 242381, 0, 0, 0, '0', 0, 45585, 0, -1, 0, 0, 8306.79, -4811.52, 73.5588, 0.792148, 300, 0, 0, NULL, 0, NULL, 32768, NULL, NULL, '', NULL, 0);

DELETE FROM `creature_template_gossip` WHERE `CreatureID` = 242381;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`, `VerifiedBuild`) VALUES
(242381, 38820, 66263);

DELETE FROM `gossip_menu` WHERE `MenuID` = 38820;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES
(38820, 237865, 66709);

DELETE FROM `gossip_menu_option` WHERE `MenuID` = 38820;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionNpc`, `OptionText`, `OptionBroadcastTextID`, `Language`, `Flags`, `ActionMenuID`, `ActionPoiID`, `GossipNpcOptionID`, `BoxCoded`, `BoxMoney`, `BoxText`, `BoxBroadcastTextID`, `SpellID`, `OverrideIconID`, `VerifiedBuild`) VALUES
(38820, 133099, 0, 0, 'Lor\'themar will need the services of the Reliquary.', 0, 0, 1, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 66263),
(38820, 136352, 1, 0, 'Remind me who you are.', 0, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 66263);

UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` = 242381 AND `AIName` = '';

DELETE FROM `smart_scripts` WHERE `entryorguid` = 242381 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `Difficulties`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param_string`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `action_param7`, `action_param_string`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_param_string`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(242381, 0, 0, 1, '', 62, 0, 100, 0, 38820, 0, 0, 0, 0, '', 33, 242435, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'On gossip option select - Give kill credit to the invoker'),
(242381, 0, 1, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 72, 0, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Linked - Close gossip');
