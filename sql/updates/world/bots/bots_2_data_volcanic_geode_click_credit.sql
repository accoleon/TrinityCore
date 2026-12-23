-- A clickable geode: the click throws a pickaxe at it, the hit gives the click's kill credit to the clicker,
-- and the geode despawns until it respawns. The credit is on the click spell's own hit, which reaches one
-- geode; the spell it triggers also hits an area. The click is offered while the quest is taken and not complete.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup`=193671 AND `SourceEntry`=382013;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(18, 193671, 382013, 0, 0, 47, 0, 69965, 8, 0, '', 'Volcanic Geode spell click: quest taken and not complete');

DELETE FROM `creature` WHERE `guid` IN (99871900, 99871901, 99871902, 99871903, 99871904, 99871905, 99871906, 99871907, 99871908, 99871909, 99871910, 99871911, 99871912, 99871913, 99871914);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99871900, 193671, 2444, 13644, 13939, 3589.91, -1295.37, 119.9, 0.41, 60),
(99871901, 193671, 2444, 13644, 13939, 3604.8, -1244.29, 130.7, 2.87, 60),
(99871902, 193671, 2444, 13644, 13939, 3659.08, -1214.76, 147.6, 5.12, 60),
(99871903, 193671, 2444, 13644, 13939, 3578.2, -1160.48, 145.9, 1.33, 60),
(99871904, 193671, 2444, 13644, 13939, 3557.45, -1165.27, 141.6, 3.74, 60),
(99871905, 193671, 2444, 13644, 13939, 3569.69, -1220.34, 123.2, 0.98, 60),
(99871906, 193671, 2444, 13644, 13939, 3426.56, -1335.27, 105.2, 4.56, 60),
(99871907, 193671, 2444, 13644, 13939, 3439.33, -1379.97, 102.6, 2.11, 60),
(99871908, 193671, 2444, 13644, 13939, 3494.67, -1281.8, 104.7, 5.89, 60),
(99871909, 193671, 2444, 13644, 13939, 3515.95, -1321.71, 112, 1.77, 60),
(99871910, 193671, 2444, 13644, 13939, 3515.95, -1241.89, 113.4, 3.19, 60),
(99871911, 193671, 2444, 13644, 13939, 3400.49, -1394.33, 104.8, 0.22, 60),
(99871912, 193671, 2444, 13644, 13939, 3378.15, -1424.66, 102.1, 4.98, 60),
(99871913, 193671, 2444, 13644, 13939, 3307.92, -1367.2, 74, 2.54, 60),
(99871914, 193671, 2444, 13644, 13939, 3283.44, -1296.17, 91.4, 5.44, 60);

UPDATE `creature_template` SET `faction`=35, `npcflag`=16777216, `AIName`='SmartAI' WHERE `entry`=193671;

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry`=193671;
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`) VALUES
(193671, 382013, 1);

DELETE FROM `smart_scripts` WHERE `entryorguid`=193671 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_flags`, `event_param1`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(193671, 0, 0, 1, 8, 1, 382013, 33, 193672, 0, 7, 'Volcanic Geode - On pickaxe hit - kill credit to the invoker, once per spawn'),
(193671, 0, 1, 0, 61, 0, 0, 41, 500, 60, 1, 'Volcanic Geode - Linked - despawn and respawn');
