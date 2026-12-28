-- Colors Born Anew (92696): a click takes hold of a Withered Plant's vine (1266106 Uprooting) and the player pulls the
-- plant out by walking 11 yards away from it; spell_harandar_uprooting gives the credit. One player pulls a plant at a time.

DELETE FROM `creature` WHERE `guid` BETWEEN 99861010 AND 99861017;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99861010, 255723, 2694, 15355, -400.7, -1812.7, 1079.57, 0.0, 60, 0, 0),
(99861011, 255723, 2694, 15355, -360.3, -1827.9, 1079.78, 0.8, 60, 0, 0),
(99861012, 255723, 2694, 15355, -350.2, -1858.2, 1079.27, 1.6, 60, 0, 0),
(99861013, 255723, 2694, 15355, -441.1, -1873.3, 1080.22, 2.4, 60, 0, 0),
(99861014, 255723, 2694, 15355, -319.9, -1888.5, 1079.7, 3.2, 60, 0, 0),
(99861015, 255723, 2694, 15355, -400.7, -1903.6, 1079.49, 4.0, 60, 0, 0),
(99861016, 255723, 2694, 15355, -340.1, -1918.8, 1079.75, 4.8, 60, 0, 0),
(99861017, 255723, 2694, 15355, -400.7, -1918.8, 1080.06, 5.6, 60, 0, 0);

UPDATE `creature_template` SET `npcflag`=16777216 WHERE `entry`=255723;

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry`=255723;
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`) VALUES
(255723, 1266106, 1);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup`=255723;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ConditionStringValue1`, `Comment`) VALUES
(18, 255723, 1266106, 0, 0, 47, 0, 92696, 8, 0, 0, '', 'Withered Plant spell click: quest taken and not complete'),
(18, 255723, 1266106, 0, 0, 1, 1, 1266106, 1, 0, 1, '', 'Withered Plant spell click: nobody pulls it');

DELETE FROM `spell_script_names` WHERE `spell_id`=1266106;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1266106, 'spell_harandar_uprooting');
