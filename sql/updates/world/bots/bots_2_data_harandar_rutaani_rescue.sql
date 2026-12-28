-- Rutaani Rescue (90540): the Captured Rutaani of Fungal Cleft. A click frees one, which credits it, and it is gone until it respawns.
-- Sources: the points (Wowhead, 14 of them), the click (Zygor and RestedXP).
-- Estimates: the click's spell (the client's generic Release Captive; no source names the quest's own), the respawn time,
-- the orientations, 3 yards beside the point, where the cleft's fungarians stand, and the heights (the navmesh floor).

DELETE FROM `creature` WHERE `guid` BETWEEN 99862010 AND 99862023;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99862010, 237592, 2694, 15355, 1298.4, 52.7, 1242.48, 0.0, 60),
(99862011, 237592, 2694, 15355, 1288.3, 52.7, 1241.64, 1.7, 60),
(99862012, 237592, 2694, 15355, 1106.5, 37.5, 1233.13, 3.4, 60),
(99862013, 237592, 2694, 15355, 1355.9, 19.9, 1238.78, 5.1, 60),
(99862014, 237592, 2694, 15355, 1146.9, -7.9, 1226.30, 0.5, 60),
(99862015, 237592, 2694, 15355, 1328.6, -38.2, 1228.71, 2.2, 60),
(99862016, 237592, 2694, 15355, 1076.3, -53.3, 1220.35, 3.9, 60),
(99862017, 237592, 2694, 15355, 1197.4, -83.6, 1221.40, 5.6, 60),
(99862018, 237592, 2694, 15355, 1157.0, -83.6, 1220.11, 1.0, 60),
(99862019, 237592, 2694, 15355, 1318.5, -144.2, 1258.43, 2.7, 60),
(99862020, 237592, 2694, 15355, 1126.7, -159.4, 1222.65, 4.4, 60),
(99862021, 237592, 2694, 15355, 1308.5, -189.6, 1259.89, 6.1, 60),
(99862022, 237592, 2694, 15355, 1227.7, -189.6, 1229.44, 1.6, 60),
(99862023, 237592, 2694, 15355, 1268.1, -219.9, 1256.19, 3.3, 60);

UPDATE `creature_template` SET `npcflag`=16777216, `AIName`='SmartAI' WHERE `entry`=237592;

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry`=237592;
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`) VALUES
(237592, 1259069, 1);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup`=237592;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `ConditionTypeOrReference`, `ConditionValue1`, `ConditionValue2`, `Comment`) VALUES
(18, 237592, 1259069, 47, 90540, 8, 'Captured Rutaani spell click: quest taken and not complete');

DELETE FROM `smart_scripts` WHERE `entryorguid`=237592 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_flags`, `event_param1`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(237592, 0, 0, 1, 8, 1, 1259069, 33, 237592, 0, 7, 'Captured Rutaani - On spell hit Release Captive - Credit the invoker, once per spawn'),
(237592, 0, 1, 0, 61, 0, 0, 41, 1500, 60, 1, 'Captured Rutaani - On link - Despawn and respawn');
