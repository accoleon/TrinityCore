-- Ohn'ahran Plains, quest 70374 "Himia, the Blessed" (objective 430311: kill Earth Elemental 190173, "Defeat the elements").
-- Himia's "I am ready." (GossipOptionID 56476, the Zygor `|gossip 56476`) starts three waves of elementals that attack the
-- player who picked it, each wave as soon as the last one dies: Primal Fire Elementals 191108/191110, then Water Fury 191111
-- with Elementary Drops 191113, then the Earth Elemental 190173 whose kill is the objective. The wave creatures are the ones
-- Wowhead places at the event (49.2-49.4, 49.2-49.6). The waves are two fire, Water Fury with one drop, and the Earth
-- Elemental: fewer than retail's 3/7/5 so a player at the quest's lowest level clears them alone. The wave rows are the
-- summon rows of Himia's script below; a wave's size is its summon rows and the counter value that ends it.
-- Not retail-accurate: the gossip menu id and its text are local (no sniffed menu exists for Himia), Himia says nothing.

-- The Earth Elemental is the last wave and the Primal Fire Elemental 182211 is placed only at the event site (Wowhead
-- 49.2,49.6): summoned wave creatures, not standing spawns.
DELETE FROM `creature` WHERE `guid` = 99032084 AND `id` = 190173;
DELETE FROM `creature` WHERE `guid` = 99008509 AND `id` = 182211;
DELETE FROM `creature_addon` WHERE `guid` IN (99032084, 99008509);

-- The wave creatures fight the player (their template faction is friendly); nothing else spawns or summons them.
UPDATE `creature_template` SET `faction` = 14 WHERE `entry` IN (191108, 191110, 191111, 191113);
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` IN (191108, 191110, 191111, 191113);

DELETE FROM `gossip_menu` WHERE `MenuID` = 91505;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES (91505, 68, 0);
DELETE FROM `gossip_menu_option` WHERE `MenuID` = 91505;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionNpc`, `OptionText`, `OptionBroadcastTextID`, `Language`, `Flags`, `ActionMenuID`, `ActionPoiID`, `GossipNpcOptionID`, `BoxCoded`, `BoxMoney`, `BoxText`, `BoxBroadcastTextID`, `SpellID`, `OverrideIconID`, `VerifiedBuild`) VALUES
(91505, 56476, 0, 0, 'I am ready.', 0, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 0);
DELETE FROM `creature_template_gossip` WHERE `CreatureID` = 190950;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`, `VerifiedBuild`) VALUES (190950, 91505, 0);

-- The option is offered while 70374 is in the player's log and not complete.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 15 AND `SourceGroup` = 91505 AND `SourceEntry` = 0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(15, 91505, 0, 0, 0, 9, 0, 70374, 0, 0, 0, 0, 0, '', 'Himia, the Blessed - "I am ready." while quest 70374 is taken');

-- Himia: phase 1 idle, phase 2 waves running. Counter 1 counts her dead summons: 2 ends the fire wave, 4 the water wave.
-- The waves spawn around the stored player (target 12, id 1) and attack them. Timed event 2 returns her to idle when a wave
-- is not cleared within 5 minutes. A wave creature that evades (the player left combat or died) tells Himia (data 1 = 1) and
-- despawns: the event ends and starts over on the next "I am ready.".
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` IN (190950, 190173);
DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` IN (190950, 190173, 191108, 191110, 191111, 191113);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `Difficulties`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param_string`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `action_param7`, `action_param_string`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_param_string`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(190950, 0, 0, 0, '', 37, 0, 100, 0, 0, 0, 0, 0, 0, '', 22, 1, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Himia - On AI init - set phase 1 (idle)'),
(190950, 0, 1, 2, '', 62, 1, 100, 0, 91505, 0, 0, 0, 0, '', 72, 0, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Himia - On gossip option 0 selected (idle) - close gossip'),
(190950, 0, 2, 3, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 64, 1, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Himia - Linked - store the invoker as target 1'),
(190950, 0, 3, 4, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 22, 2, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Himia - Linked - set phase 2 (waves running)'),
(190950, 0, 4, 5, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 63, 1, 0, 1, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Himia - Linked - counter 1 = 0'),
(190950, 0, 5, 6, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 12, 191108, 4, 120000, 0, 4, 1, 0, NULL, 12, 1, 0, 0, 0, NULL, 6, -12, 0, 0, 'Himia - Linked - summon Primal Fire Elemental near target 1, attack it'),
(190950, 0, 6, 8, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 12, 191110, 4, 120000, 0, 4, 1, 0, NULL, 12, 1, 0, 0, 0, NULL, -2, -14, 0, 0, 'Himia - Linked - summon Primal Fire Elemental near target 1, attack it'),
(190950, 0, 8, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 67, 2, 300000, 300000, 0, 0, 100, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Himia - Linked - idle again in 5 minutes'),
(190950, 0, 10, 0, '', 82, 2, 100, 0, 0, 0, 0, 0, 0, '', 63, 1, 1, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Himia - On summoned unit died (waves running) - counter 1 + 1'),
(190950, 0, 11, 12, '', 77, 2, 100, 0, 1, 2, 0, 0, 0, '', 12, 191111, 4, 120000, 0, 4, 1, 0, NULL, 12, 1, 0, 0, 0, NULL, 4, -12, 0, 0, 'Himia - On counter 1 = 2 (fire wave dead) - summon Water Fury near target 1, attack it'),
(190950, 0, 12, 14, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 12, 191113, 4, 120000, 0, 4, 1, 0, NULL, 12, 1, 0, 0, 0, NULL, -4, -12, 0, 0, 'Himia - Linked - summon Elementary Drop near target 1, attack it'),
(190950, 0, 14, 15, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 74, 2, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Himia - Linked - drop the idle timer'),
(190950, 0, 15, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 67, 2, 300000, 300000, 0, 0, 100, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Himia - Linked - idle again in 5 minutes'),
(190950, 0, 16, 17, '', 77, 2, 100, 0, 1, 4, 0, 0, 0, '', 12, 190173, 4, 120000, 0, 4, 1, 0, NULL, 12, 1, 0, 0, 0, NULL, 6, -14, 0, 0, 'Himia - On counter 1 = 4 (water wave dead) - summon Earth Elemental near target 1, attack it'),
(190950, 0, 17, 18, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 74, 2, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Himia - Linked - drop the idle timer'),
(190950, 0, 18, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 67, 2, 300000, 300000, 0, 0, 100, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Himia - Linked - idle again in 5 minutes'),
(190950, 0, 20, 21, '', 82, 2, 100, 0, 190173, 0, 0, 0, 0, '', 33, 190173, 0, 0, 0, 0, 0, 0, NULL, 12, 1, 0, 0, 0, NULL, 0, 0, 0, 0, 'Himia - On Earth Elemental died (waves running) - credit 190173 to target 1 (70374)'),
(190950, 0, 21, 22, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 74, 2, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Himia - Linked - drop the idle timer'),
(190950, 0, 22, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 22, 1, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Himia - Linked - set phase 1 (idle)'),
(190950, 0, 23, 0, '', 59, 2, 100, 0, 2, 0, 0, 0, 0, '', 22, 1, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Himia - On timed event 2 (waves running) - set phase 1 (idle)'),
(190950, 0, 24, 25, '', 38, 2, 100, 0, 1, 1, 0, 0, 0, '', 74, 2, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Himia - On data 1 = 1 (a wave creature evaded) - drop the idle timer'),
(190950, 0, 25, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 22, 1, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Himia - Linked - set phase 1 (idle)'),
-- Earth Elemental: Terrain Slam at its victim. Its Break Apart (392369) is an instakill on itself and is not cast.
(190173, 0, 0, 0, '', 0, 0, 100, 0, 5000, 8000, 10000, 14000, 0, '', 11, 392449, 0, 0, 0, 0, 0, 0, NULL, 2, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Earth Elemental - In combat - cast Terrain Slam on the victim'),
-- Every wave creature: leaving combat ends the event.
(191108, 0, 0, 1, '', 7, 0, 100, 0, 0, 0, 0, 0, 0, '', 45, 1, 1, 0, 0, 0, 0, 0, NULL, 23, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Primal Fire Elemental - On evade - data 1 = 1 to its summoner (Himia: the event ends)'),
(191108, 0, 1, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 41, 0, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Primal Fire Elemental - Linked - despawn'),
(191110, 0, 0, 1, '', 7, 0, 100, 0, 0, 0, 0, 0, 0, '', 45, 1, 1, 0, 0, 0, 0, 0, NULL, 23, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Primal Fire Elemental - On evade - data 1 = 1 to its summoner (Himia: the event ends)'),
(191110, 0, 1, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 41, 0, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Primal Fire Elemental - Linked - despawn'),
(191111, 0, 0, 1, '', 7, 0, 100, 0, 0, 0, 0, 0, 0, '', 45, 1, 1, 0, 0, 0, 0, 0, NULL, 23, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Water Fury - On evade - data 1 = 1 to its summoner (Himia: the event ends)'),
(191111, 0, 1, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 41, 0, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Water Fury - Linked - despawn'),
(191113, 0, 0, 1, '', 7, 0, 100, 0, 0, 0, 0, 0, 0, '', 45, 1, 1, 0, 0, 0, 0, 0, NULL, 23, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Elementary Drop - On evade - data 1 = 1 to its summoner (Himia: the event ends)'),
(191113, 0, 1, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 41, 0, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Elementary Drop - Linked - despawn'),
(190173, 0, 10, 11, '', 7, 0, 100, 0, 0, 0, 0, 0, 0, '', 45, 1, 1, 0, 0, 0, 0, 0, NULL, 23, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Earth Elemental - On evade - data 1 = 1 to its summoner (Himia: the event ends)'),
(190173, 0, 11, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 41, 0, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Earth Elemental - Linked - despawn');
