-- A Foe Unseen (86642): the five traces of the Amani, each investigated once by a player. The hidden objective of a trace tells whether it was.
-- Vanatha's trail (240865) is found by coming near, the other four by a click: the crate that holds the Lightbloom Axe (244469), the dead feller, the
-- missive and the lumber stack. An object's own click credits its hidden objective after the script has counted the trace.
-- Places: the guides' points; heights from the navmesh. Estimates: the reach of the come-near credit and the crate's respawn time.

UPDATE `creature_template` SET `unit_flags`=33554944, `flags_extra`=128, `AIName`='SmartAI' WHERE `entry`=240865;
UPDATE `gameobject_template` SET `AIName`='SmartGameObjectAI' WHERE `entry` IN (525293, 525307, 526968);

DELETE FROM `creature` WHERE `guid` IN (99998021, 99998023);
INSERT INTO `creature` (`guid`, `id`, `map`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99998021, 240865, 0, 0, 6910, -5577.5, 175.8, 0, 60, 1, 1),
(99998023, 245219, 0, 0, 6833.5, -5788.5, 224.6, 1.2, 60, 0, 0);

DELETE FROM `gameobject` WHERE `guid`=99945090;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99945090, 525307, 0, 6875, -5564, 174, 0, 0, 1, 10, 255, 1);
DELETE FROM `gameobject_loot_template` WHERE `Entry`=133432 AND `Item`=244469;
INSERT INTO `gameobject_loot_template` (`Entry`, `ItemType`, `Item`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`, `Comment`) VALUES
(133432, 0, 244469, 100, 1, 1, 0, 1, 1, 'Shipment Crate - Lightbloom Axe');

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (240865, 245219);
DELETE FROM `smart_scripts` WHERE `source_type`=1 AND `entryorguid` IN (525293, 525307, 526968);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(240865, 0, 0, 1, 10, 1, 12, 1000, 1000, 1, 33, 245221, 0, 7, 'Vanatha''s trail - A player within 12 yd - Quest Credit'),
(240865, 0, 1, 0, 61, 0, 0, 0, 0, 0, 33, 240865, 0, 7, 'Vanatha''s trail - A player within 12 yd - This trace is found'),
(245219, 0, 0, 1, 64, 0, 0, 0, 0, 0, 72, 0, 0, 7, 'Dead Amani Feller - Clicked - Close Gossip'),
(245219, 0, 1, 2, 61, 0, 0, 0, 0, 0, 33, 245221, 0, 7, 'Dead Amani Feller - Clicked - Quest Credit'),
(245219, 0, 2, 0, 61, 0, 0, 0, 0, 0, 153, 0, 0, 7, 'Dead Amani Feller - Clicked - Talk Credit'),
(525293, 1, 0, 0, 64, 1, 0, 0, 0, 0, 33, 245221, 0, 7, 'Amani Missive - Clicked - Quest Credit'),
(525307, 1, 0, 0, 64, 1, 0, 0, 0, 0, 33, 245221, 0, 7, 'Shipment Crate - Clicked - Quest Credit'),
(526968, 1, 0, 0, 64, 1, 0, 0, 0, 0, 33, 245221, 0, 7, 'Lightbloom Lumber Stack - Clicked - Quest Credit');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceId`=0 AND `SourceEntry` IN (240865, 245219);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceId`=1 AND `SourceEntry` IN (525293, 525307, 526968);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(22, 1, 240865, 0, 0, 47, 0, 86642, 8, 0, 0, 'Vanatha''s trail - counts once'),
(22, 1, 240865, 0, 0, 48, 0, 465045, 0, 0, 0, 'Vanatha''s trail - counts once'),
(22, 1, 525307, 1, 0, 47, 0, 86642, 8, 0, 0, 'Shipment Crate - until the axe is taken'),
(22, 1, 525307, 1, 0, 48, 0, 461953, 0, 0, 0, 'Shipment Crate - until the axe is taken'),
(22, 1, 245219, 0, 0, 47, 0, 86642, 8, 0, 0, 'Dead Amani Feller - counts once'),
(22, 1, 245219, 0, 0, 48, 0, 461955, 0, 0, 0, 'Dead Amani Feller - counts once'),
(22, 1, 525293, 1, 0, 47, 0, 86642, 8, 0, 0, 'Amani Missive - counts once'),
(22, 1, 525293, 1, 0, 48, 0, 461954, 0, 0, 0, 'Amani Missive - counts once'),
(22, 1, 526968, 1, 0, 47, 0, 86642, 8, 0, 0, 'Lightbloom Lumber Stack - counts once'),
(22, 1, 526968, 1, 0, 48, 0, 461942, 0, 0, 0, 'Lightbloom Lumber Stack - counts once');
