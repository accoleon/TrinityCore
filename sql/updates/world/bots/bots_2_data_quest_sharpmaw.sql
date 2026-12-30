-- Sharpmaw (86738): the lynx lies at the place of both objectives. Coming near her credits the approach, and the click on her casts Examine
-- (1233653), which credits the second objective.
-- Place: quest_poi_points. Estimates: the reach of the approach, 15 yd, and that she lies there dead.

UPDATE `creature_template` SET `npcflag`=16777216, `unit_flags`=768, `AIName`='SmartAI' WHERE `entry`=237392;

DELETE FROM `creature_template_addon` WHERE `entry`=237392;
INSERT INTO `creature_template_addon` (`entry`, `StandState`) VALUES
(237392, 7);

DELETE FROM `creature` WHERE `guid` IN (99998607);
INSERT INTO `creature` (`guid`, `id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99998607, 237392, 7158, -4169, 114.93, 0, 60);

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (237392);
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES
(237392, 1233653, 1, 0);

DELETE FROM `conditions` WHERE (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`) IN ((18, 237392, 1233653, 0));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `Comment`) VALUES
(18, 237392, 1233653, 0, 0, 47, 0, 86738, 8, 0, '', 0, 'Sharpmaw: examined while the quest is in progress'),
(18, 237392, 1233653, 0, 0, 48, 0, 459214, 0, 1, '', 0, 'Sharpmaw: examined once approached'),
(18, 237392, 1233653, 0, 0, 48, 0, 461447, 0, 0, '', 0, 'Sharpmaw: examined once');

DELETE FROM `smart_scripts` WHERE (`entryorguid`, `source_type`) IN ((237392, 0));
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_param1`, `comment`) VALUES
(237392, 0, 0, 0, 60, 1000, 1000, 1000, 1000, 33, 237392, 0, 18, 15, 'Sharpmaw - Every 1 s, players within 15 yd - Quest Credit');
