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
-- npc_himia_the_blessed runs the waves for each player on its own: the creatures are private to the player and the group.
-- A wave creature that evades (the player left combat or died) despawns: that player's event ends and starts over on the next
-- "I am ready.". Not retail-accurate: in a video another player's event is in sight.
-- The Earth Elemental is the wave-3 creature, and Primal Fire Elemental 182211 stands only at the event site (Wowhead
-- 49.2,49.6): not standing spawns.
-- The wave creatures fight the player (their template faction is friendly); nothing else spawns or summons them.
-- The option is offered while 70374 is in the player's log and not complete.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=91505 AND `SourceEntry`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(15, 91505, 0, 0, 0, 9, 0, 70374, 0, 0, '', 'Himia, the Blessed - "I am ready." while quest 70374 is taken');

UPDATE `creature_template` SET `faction`=14, `AIName`='SmartAI' WHERE `entry` IN (190173, 191110, 191111, 191113);
UPDATE `creature_template` SET `faction`=35, `npcflag`=3, `AIName`='', `ScriptName`='npc_himia_the_blessed' WHERE `entry`=190950;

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
(190173, 0, 10, 0, 7, 0, 0, 0, 0, 0, 0, 41, 0, 0, 0, 0, 0, 1, 0, 0, 0, 'Earth Elemental - On evade - despawn (its player''s event ends)'),
(191110, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 41, 0, 0, 0, 0, 0, 1, 0, 0, 0, 'Primal Fire Elemental - On evade - despawn (its player''s event ends)'),
(191111, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 41, 0, 0, 0, 0, 0, 1, 0, 0, 0, 'Water Fury - On evade - despawn (its player''s event ends)'),
(191113, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 41, 0, 0, 0, 0, 0, 1, 0, 0, 0, 'Elementary Drop - On evade - despawn (its player''s event ends)');
