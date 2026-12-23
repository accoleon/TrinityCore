-- Ohn'ahran Plains, quest 70374 "Himia, the Blessed" (objective 430311: kill Earth Elemental 190173, "Defeat the elements").
-- Himia's gossip "Are you ready to face the elements?" (broadcast_text 227781) and its option "I am ready." (GossipOptionID
-- 56476, the Zygor `|gossip 56476`) start three waves that attack the player who picked it, each on a kill:
-- 1. Himia says line 0; 3 Primal Fire Elementals 191110 around her.
-- 2. the third Primal Fire Elemental dies: line 1; Water Fury 191111 and 5 Elementary Drops 191113 east of her.
-- 3. the Water Fury dies: line 2; Earth Elemental 190173. It casts Terrain Slam, then Break Apart (392369, an instakill on
-- itself) once at 30% health; its death credits 190173 to the player who started the event.
-- Source: docs/reference/himia-70374.md (three retail videos: order, triggers, entries, counts, lines).
-- Not retail-accurate: the gossip menu and npc_text ids are local, the line broadcast_text ids are unknown (0), the Break
-- Apart health is one value inside the videos' 25-41%, and the Reformed Earth that rise from the corpse are not summoned.
-- A wave creature that evades (the player left combat or died) tells Himia and despawns: the event ends and starts over on
-- the next "I am ready.", as on retail. Timed event 2 returns her to idle when a wave stands 5 minutes.
-- The Earth Elemental is the wave-3 creature, and Primal Fire Elemental 182211 stands only at the event site (Wowhead
-- 49.2,49.6): not standing spawns.
-- The wave creatures fight the player (their template faction is friendly); nothing else spawns or summons them.
-- The option is offered while 70374 is in the player's log and not complete.
-- Himia: phase 1 idle, phase 2 waves running; counter 1 counts the dead wave-1 elementals; the waves spawn around the stored
-- player (target 12, id 1) and attack them.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=91505 AND `SourceEntry`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(15, 91505, 0, 0, 0, 9, 0, 70374, 0, 0, '', 'Himia, the Blessed - "I am ready." while quest 70374 is taken');

UPDATE `creature_template` SET `faction`=14, `AIName`='SmartAI' WHERE `entry` IN (190173, 191110, 191111, 191113);
UPDATE `creature_template` SET `faction`=35, `npcflag`=3, `AIName`='SmartAI' WHERE `entry`=190950;

DELETE FROM `creature_template_gossip` WHERE `CreatureID`=190950;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(190950, 91505);

DELETE FROM `creature_text` WHERE `CreatureID`=190950;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Probability`, `comment`) VALUES
(190950, 0, 0, 'Fire, burning bright and indiscriminate, your hunger never satisfied!', 12, 100, 'Himia, The Blessed - wave 1'),
(190950, 1, 0, 'Water, jealously watching over all that you\'ve given life to!', 12, 100, 'Himia, The Blessed - wave 2'),
(190950, 2, 0, 'Earth, the plains itself, you will not yield your land freely.', 12, 100, 'Himia, The Blessed - wave 3');

DELETE FROM `gossip_menu` WHERE `MenuID`=91505;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(91505, 91505);

DELETE FROM `gossip_menu_option` WHERE `MenuID`=91505;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`) VALUES
(91505, 56476, 0, 'I am ready.');

DELETE FROM `npc_text` WHERE `ID`=91505;
INSERT INTO `npc_text` (`ID`, `Probability0`, `BroadcastTextID0`) VALUES
(91505, 1, 227781);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (190173, 190950, 191110, 191111, 191113);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_x`, `target_y`, `comment`) VALUES
(190173, 0, 0, 0, 0, 0, 0, 5000, 8000, 10000, 14000, 11, 392449, 0, 0, 0, 0, 2, 0, 0, 0, 'Earth Elemental - In combat - cast Terrain Slam on the victim'),
(190173, 0, 1, 0, 2, 0, 1, 0, 30, 0, 0, 11, 392369, 0, 0, 0, 0, 1, 0, 0, 0, 'Earth Elemental - At 30% health, once - cast Break Apart (kills itself)'),
(190173, 0, 10, 11, 7, 0, 0, 0, 0, 0, 0, 45, 1, 1, 0, 0, 0, 23, 0, 0, 0, 'Earth Elemental - On evade - data 1 = 1 to its summoner (Himia: the event ends)'),
(190173, 0, 11, 0, 61, 0, 0, 0, 0, 0, 0, 41, 0, 0, 0, 0, 0, 1, 0, 0, 0, 'Earth Elemental - Linked - despawn'),
(190950, 0, 0, 0, 37, 0, 0, 0, 0, 0, 0, 22, 1, 0, 0, 0, 0, 1, 0, 0, 0, 'Himia - On AI init - set phase 1 (idle)'),
(190950, 0, 1, 2, 62, 1, 0, 91505, 0, 0, 0, 72, 0, 0, 0, 0, 0, 7, 0, 0, 0, 'Himia - On gossip option 0 selected (idle) - close gossip'),
(190950, 0, 2, 3, 61, 0, 0, 0, 0, 0, 0, 64, 1, 0, 0, 0, 0, 7, 0, 0, 0, 'Himia - Linked - store the invoker as target 1'),
(190950, 0, 3, 4, 61, 0, 0, 0, 0, 0, 0, 22, 2, 0, 0, 0, 0, 1, 0, 0, 0, 'Himia - Linked - set phase 2 (waves running)'),
(190950, 0, 4, 5, 61, 0, 0, 0, 0, 0, 0, 63, 1, 0, 1, 0, 0, 1, 0, 0, 0, 'Himia - Linked - counter 1 = 0'),
(190950, 0, 5, 6, 61, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 12, 1, 0, 0, 'Himia - Linked - say line 0 (Fire)'),
(190950, 0, 6, 7, 61, 0, 0, 0, 0, 0, 0, 12, 191110, 4, 120000, 4, 1, 12, 1, 6, 5, 'Himia - Linked - summon Primal Fire Elemental (wave 1) near target 1, attack it'),
(190950, 0, 7, 8, 61, 0, 0, 0, 0, 0, 0, 12, 191110, 4, 120000, 4, 1, 12, 1, -5, 6, 'Himia - Linked - summon Primal Fire Elemental (wave 1) near target 1, attack it'),
(190950, 0, 8, 9, 61, 0, 0, 0, 0, 0, 0, 12, 191110, 4, 120000, 4, 1, 12, 1, 1, -7, 'Himia - Linked - summon Primal Fire Elemental (wave 1) near target 1, attack it'),
(190950, 0, 9, 10, 61, 0, 0, 0, 0, 0, 0, 74, 2, 0, 0, 0, 0, 1, 0, 0, 0, 'Himia - Linked - drop the idle timer'),
(190950, 0, 10, 0, 61, 0, 0, 0, 0, 0, 0, 67, 2, 300000, 300000, 0, 100, 1, 0, 0, 0, 'Himia - Linked - idle again in 5 minutes'),
(190950, 0, 11, 0, 82, 2, 0, 191110, 0, 0, 0, 63, 1, 1, 0, 0, 0, 1, 0, 0, 0, 'Himia - On Primal Fire Elemental died (waves running) - counter 1 + 1'),
(190950, 0, 12, 13, 77, 2, 0, 1, 3, 0, 0, 1, 1, 0, 0, 0, 0, 12, 1, 0, 0, 'Himia - On counter 1 = 3 (wave 1 dead) - say line 1 (Water)'),
(190950, 0, 13, 14, 61, 0, 0, 0, 0, 0, 0, 12, 191111, 4, 120000, 4, 1, 12, 1, 2, -16, 'Himia - Linked - summon Water Fury (wave 2) near target 1, attack it'),
(190950, 0, 14, 15, 61, 0, 0, 0, 0, 0, 0, 12, 191113, 4, 120000, 4, 1, 12, 1, -3, -15, 'Himia - Linked - summon Elementary Drop (wave 2) near target 1, attack it'),
(190950, 0, 15, 16, 61, 0, 0, 0, 0, 0, 0, 12, 191113, 4, 120000, 4, 1, 12, 1, 5, -18, 'Himia - Linked - summon Elementary Drop (wave 2) near target 1, attack it'),
(190950, 0, 16, 17, 61, 0, 0, 0, 0, 0, 0, 12, 191113, 4, 120000, 4, 1, 12, 1, 0, -20, 'Himia - Linked - summon Elementary Drop (wave 2) near target 1, attack it'),
(190950, 0, 17, 18, 61, 0, 0, 0, 0, 0, 0, 12, 191113, 4, 120000, 4, 1, 12, 1, 7, -13, 'Himia - Linked - summon Elementary Drop (wave 2) near target 1, attack it'),
(190950, 0, 18, 19, 61, 0, 0, 0, 0, 0, 0, 12, 191113, 4, 120000, 4, 1, 12, 1, -5, -19, 'Himia - Linked - summon Elementary Drop (wave 2) near target 1, attack it'),
(190950, 0, 19, 20, 61, 0, 0, 0, 0, 0, 0, 74, 2, 0, 0, 0, 0, 1, 0, 0, 0, 'Himia - Linked - drop the idle timer'),
(190950, 0, 20, 0, 61, 0, 0, 0, 0, 0, 0, 67, 2, 300000, 300000, 0, 100, 1, 0, 0, 0, 'Himia - Linked - idle again in 5 minutes'),
(190950, 0, 21, 22, 82, 2, 0, 191111, 0, 0, 0, 1, 2, 0, 0, 0, 0, 12, 1, 0, 0, 'Himia - On Water Fury died (waves running) - say line 2 (Earth)'),
(190950, 0, 22, 23, 61, 0, 0, 0, 0, 0, 0, 12, 190173, 4, 120000, 4, 1, 12, 1, 8, 8, 'Himia - Linked - summon Earth Elemental (wave 3) near target 1, attack it'),
(190950, 0, 23, 24, 61, 0, 0, 0, 0, 0, 0, 74, 2, 0, 0, 0, 0, 1, 0, 0, 0, 'Himia - Linked - drop the idle timer'),
(190950, 0, 24, 0, 61, 0, 0, 0, 0, 0, 0, 67, 2, 300000, 300000, 0, 100, 1, 0, 0, 0, 'Himia - Linked - idle again in 5 minutes'),
(190950, 0, 25, 26, 82, 2, 0, 190173, 0, 0, 0, 33, 190173, 0, 0, 0, 0, 12, 1, 0, 0, 'Himia - On Earth Elemental died (waves running) - credit 190173 to target 1 (70374)'),
(190950, 0, 26, 27, 61, 0, 0, 0, 0, 0, 0, 74, 2, 0, 0, 0, 0, 1, 0, 0, 0, 'Himia - Linked - drop the idle timer'),
(190950, 0, 27, 0, 61, 0, 0, 0, 0, 0, 0, 22, 1, 0, 0, 0, 0, 1, 0, 0, 0, 'Himia - Linked - set phase 1 (idle)'),
(190950, 0, 28, 0, 59, 2, 0, 2, 0, 0, 0, 22, 1, 0, 0, 0, 0, 1, 0, 0, 0, 'Himia - On timed event 2 (waves running) - set phase 1 (idle)'),
(190950, 0, 29, 30, 38, 2, 0, 1, 1, 0, 0, 74, 2, 0, 0, 0, 0, 1, 0, 0, 0, 'Himia - On data 1 = 1 (a wave creature evaded) - drop the idle timer'),
(190950, 0, 30, 0, 61, 0, 0, 0, 0, 0, 0, 22, 1, 0, 0, 0, 0, 1, 0, 0, 0, 'Himia - Linked - set phase 1 (idle)'),
(191110, 0, 0, 1, 7, 0, 0, 0, 0, 0, 0, 45, 1, 1, 0, 0, 0, 23, 0, 0, 0, 'Primal Fire Elemental - On evade - data 1 = 1 to its summoner (Himia: the event ends)'),
(191110, 0, 1, 0, 61, 0, 0, 0, 0, 0, 0, 41, 0, 0, 0, 0, 0, 1, 0, 0, 0, 'Primal Fire Elemental - Linked - despawn'),
(191111, 0, 0, 1, 7, 0, 0, 0, 0, 0, 0, 45, 1, 1, 0, 0, 0, 23, 0, 0, 0, 'Water Fury - On evade - data 1 = 1 to its summoner (Himia: the event ends)'),
(191111, 0, 1, 0, 61, 0, 0, 0, 0, 0, 0, 41, 0, 0, 0, 0, 0, 1, 0, 0, 0, 'Water Fury - Linked - despawn'),
(191113, 0, 0, 1, 7, 0, 0, 0, 0, 0, 0, 45, 1, 1, 0, 0, 0, 23, 0, 0, 0, 'Elementary Drop - On evade - data 1 = 1 to its summoner (Himia: the event ends)'),
(191113, 0, 1, 0, 61, 0, 0, 0, 0, 0, 0, 41, 0, 0, 0, 0, 0, 1, 0, 0, 0, 'Elementary Drop - Linked - despawn');
