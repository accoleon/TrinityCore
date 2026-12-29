-- Overwhelming Darkness (90910): Kalgorg at Locus Point is sacrificed by a click, and Lucia Nightbreaker waits outside the
-- Den of Predaxes, where she takes the quest and gives the next ones.
-- Points: Zygor (Kalgorg), quest_poi_points (Lucia). Ground z: the navmesh floor. Estimates: the orientations, the respawn.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup`=241357 AND `SourceEntry`=1241648 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=32 AND `SourceGroup`=5 AND `SourceEntry`=241357 AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ConditionStringValue1`, `Comment`) VALUES
(18, 241357, 1241648, 0, 0, 47, 0, 90910, 8, 0, 0, '', '241357 click - quest 90910 in progress and the objective open'),
(18, 241357, 1241648, 0, 0, 48, 0, 462563, 0, 1, 1, '', '241357 click - quest 90910 in progress and the objective open'),
(32, 5, 241357, 0, 0, 47, 0, 90910, 8, 0, 0, '', 'Kalgorg - visible until sacrificed in Overwhelming Darkness'),
(32, 5, 241357, 0, 0, 48, 0, 462563, 0, 0, 0, '', 'Kalgorg - visible until sacrificed in Overwhelming Darkness');

DELETE FROM `creature` WHERE `guid` BETWEEN 99988156 AND 99988157;
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99988156, 241357, 2771, 546.6, 489.8, -237.94, 2.5, 20, 0, 0),
(99988157, 239720, 2771, 329, -72, -428.46, 4.7, 120, 0, 0);

UPDATE `creature_template` SET `npcflag`=16777216 WHERE `entry`=241357;
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=241357;

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (241357);
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`) VALUES
(241357, 1241648, 1);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (241357);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(241357, 0, 0, 1, 8, 1241648, 0, 0, 0, 0, 33, 241357, 0, 7, 0, 0, 0, 0, 'Kalgorg - Sacrificed - Credit'),
(241357, 0, 1, 0, 61, 0, 0, 0, 0, 0, 41, 1000, 20, 1, 0, 0, 0, 0, 'Linked - Despawn and respawn');
