-- Deepening Shadows (91854): three disputes in Silvermoon City. The fruit vendor and Commander Venel Lightblood are talked
-- to; a Doomsayer either gives in or turns out to be a Twilight's Blade Cultist who attacks and counts when killed.
-- Points: RestedXP and Zygor map points on UiMap 2393, z from the navmesh. Options: ids and text as Zygor names them.
-- Estimates: orientations, the respawn of a minute, that every second Doomsayer is a cultist, the cultist's level range
-- (content tuning 3313 of the city's guards).

DELETE FROM `creature` WHERE `guid` BETWEEN 99863000 AND 99863019;
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99863010, 248630, 0, 8246.1, -4619.8, 18.84, 1.6, 120, 0, 0),
(99863000, 248826, 0, 8413.9, -4522.4, 20.81, 0.0, 60, 0, 0),
(99863001, 248826, 0, 8336.5, -4535.6, 19.29, 1.3, 60, 0, 0),
(99863002, 248826, 0, 8340.4, -4631.6, 18.84, 2.6, 60, 0, 0),
(99863003, 248826, 0, 8333.3, -4684.1, 19.01, 3.9, 60, 0, 0),
(99863004, 248826, 0, 8671.3, -4641.4, 19.18, 5.2, 60, 0, 0),
(99863005, 248826, 0, 8686.9, -4616.2, 18.99, 0.22, 60, 0, 0),
(99863006, 248826, 0, 8680.1, -4566.2, 24.33, 1.52, 60, 0, 0),
(99863007, 248826, 0, 8614.7, -4593.4, 18.99, 2.82, 60, 0, 0),
(99863008, 248826, 0, 8576.9, -4522.7, 18.99, 4.12, 60, 0, 0),
(99863009, 248826, 0, 8498.1, -4521.3, 18.84, 5.42, 60, 0, 0);

UPDATE `creature_template` SET `npcflag`=`npcflag`|1, `AIName`='SmartAI' WHERE `entry` IN (248630, 248826, 249174);
UPDATE `creature_template_difficulty` SET `ContentTuningID`=3313, `HealthScalingExpansion`=11 WHERE `Entry`=249040 AND `DifficultyID`=0;

DELETE FROM `gossip_menu` WHERE `MenuID` IN (10248630, 10248631, 10248826, 10249174);
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(10248630, 16777215),
(10248631, 16777215),
(10248826, 16777215),
(10249174, 16777215);

DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (248630, 248826, 249174);
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(248630, 10248630),
(248826, 10248826),
(249174, 10249174);

DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (10248630, 10248631, 10248826, 10249174);
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionNpc`, `OptionText`, `Flags`, `ActionMenuID`) VALUES
(10248630, 135203, 0, 0, 'Why are you seizing people?', 1, 10248631),
(10248631, 135204, 0, 0, 'Arresting citizens is not why the Vanguard are here.', 1, 0),
(10248826, 135052, 0, 0, '<Hail the victories of the Vanguard and sin''dorei you have seen so far.>', 1, 0),
(10249174, 135112, 0, 0, '<Explain the events of the Sunwell.>', 1, 0);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup` IN (10248630, 10248631, 10248826, 10249174);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ConditionStringValue1`, `Comment`) VALUES
(15, 10248630, 0, 0, 0, 47, 0, 91854, 8, 0, 0, '', 'Commander Venel Lightblood - option while Deepening Shadows is open'),
(15, 10248631, 0, 0, 0, 47, 0, 91854, 8, 0, 0, '', 'Commander Venel Lightblood - option while Deepening Shadows is open'),
(15, 10248826, 0, 0, 0, 47, 0, 91854, 8, 0, 0, '', 'Doomsayer - option while Deepening Shadows is open'),
(15, 10249174, 0, 0, 0, 47, 0, 91854, 8, 0, 0, '', 'Sin''dorei Fruit Vendor - option while Deepening Shadows is open');

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (248630, 248826, 249174);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_flags`, `event_param1`, `event_param2`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `target_type`, `target_param1`, `target_param2`, `comment`) VALUES
(248630, 0, 0, 1, 62, 0, 0, 10248631, 0, 72, 0, 0, 0, 7, 0, 0, 'Commander Venel Lightblood - On gossip option 0 - Close gossip'),
(248630, 0, 1, 0, 61, 0, 0, 0, 0, 33, 248630, 0, 0, 7, 0, 0, 'Commander Venel Lightblood - On link - Credit the released prisoner'),
(249174, 0, 0, 1, 62, 0, 0, 10249174, 0, 72, 0, 0, 0, 7, 0, 0, 'Sin''dorei Fruit Vendor - On gossip option 0 - Close gossip'),
(249174, 0, 1, 0, 61, 0, 0, 0, 0, 33, 249174, 0, 0, 7, 0, 0, 'Sin''dorei Fruit Vendor - On link - Credit the settled dispute'),
(248826, 0, 0, 0, 11, 0, 0, 0, 0, 30, 1, 2, 0, 1, 0, 0, 'Doomsayer - On respawn - Phase 1 (gives in) or phase 2 (a cultist)'),
(248826, 0, 1, 2, 62, 1, 0, 10248826, 0, 72, 0, 0, 0, 7, 0, 0, 'Doomsayer - On gossip option 0 (phase 1) - Close gossip'),
(248826, 0, 2, 3, 61, 0, 0, 0, 0, 33, 248826, 0, 0, 7, 0, 0, 'Doomsayer - On link - Credit the rebuffed Doomsayer'),
(248826, 0, 3, 0, 61, 0, 0, 0, 0, 41, 1000, 0, 0, 1, 0, 0, 'Doomsayer - On link - Despawn'),
(248826, 0, 4, 5, 62, 2, 0, 10248826, 0, 72, 0, 0, 0, 7, 0, 0, 'Doomsayer - On gossip option 0 (phase 2) - Close gossip'),
(248826, 0, 5, 6, 61, 0, 0, 0, 0, 36, 249040, 0, 0, 1, 0, 0, 'Doomsayer - On link - Become a Twilight''s Blade Cultist'),
(248826, 0, 6, 7, 61, 0, 0, 0, 0, 2, 14, 0, 0, 1, 0, 0, 'Doomsayer - On link - Hostile'),
(248826, 0, 7, 0, 61, 0, 0, 0, 0, 49, 0, 0, 0, 7, 0, 0, 'Doomsayer - On link - Attack'),
(248826, 0, 8, 0, 7, 0, 0, 0, 0, 41, 1000, 0, 0, 1, 0, 0, 'Doomsayer - On evade - Despawn');
