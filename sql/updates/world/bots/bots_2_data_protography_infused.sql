-- Competitive Protography (66525), The Waking Shores: photograph an Infused Proto-Dragon Egg and an Infused Proto-Drake
-- with Wulferd's camera (Catalog 372815, see 2026_12_04_14_world_wulferd_camera_catalog.sql).
-- The objectives are the credit creatures 193796 "Camera Credit Infused Egg [DNT]" and 193797 "Camera Credit Infused
-- Proto-drake [DNT]"; no table in this tree or the LoreWalker TDB credits them. Inferred from the spell data and the quest:
-- conditions -> Catalog's cone also accepts Infused Proto-Dragon Egg 193807 and Infused Proto-Drake 194200;
-- smart_scripts -> each, hit by Catalog, gives its credit creature's kill credit to the caster;
-- creature -> one Infused Proto-Drake 194200 (unspawned template), flying a circle of radius 20 at z 65 round
-- the guide point (884,1491) ("a large grey dragon that flies in a circle nearby"); the radius and
-- z are inferred, the ground there is z 35-47.
-- MoveType 3 is TakeOff: the drake flies the closed path.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=1 AND `SourceEntry`=372815 AND `SourceId`=0 AND `ConditionTypeOrReference`=31 AND `ConditionTarget`=0 AND `ConditionValue1`=3 AND `ConditionValue3`=0 AND `ConditionStringValue1`='' AND (`ElseGroup`, `ConditionValue2`) IN ((3, 193807), (4, 194200));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(13, 1, 372815, 0, 3, 31, 0, 3, 193807, 0, '', 'Catalog - target Infused Proto-Dragon Egg'),
(13, 1, 372815, 0, 4, 31, 0, 3, 194200, 0, '', 'Catalog - target Infused Proto-Drake');

DELETE FROM `creature` WHERE `guid`=99466523;
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `MovementType`) VALUES
(99466523, 194200, 2444, 904, 1491, 65, 1.57, 2);

DELETE FROM `creature_addon` WHERE `guid`=99466523;
INSERT INTO `creature_addon` (`guid`, `PathId`, `AnimTier`, `auras`) VALUES
(99466523, 99443001, 3, '');

UPDATE `creature_template` SET `faction`=35, `AIName`='SmartAI' WHERE `entry`=193807;

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (193807, 194200);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(193807, 0, 0, 0, 8, 372815, 33, 193796, 7, 'Infused Proto-Dragon Egg - On Spellhit Catalog - Quest Credit Camera Credit Infused Egg [DNT] to Invoker'),
(194200, 0, 0, 0, 8, 372815, 33, 193797, 7, 'Infused Proto-Drake - On Spellhit Catalog - Quest Credit Camera Credit Infused Proto-drake [DNT] to Invoker');

DELETE FROM `waypoint_path` WHERE `PathId`=99443001;
INSERT INTO `waypoint_path` (`PathId`, `MoveType`, `Comment`) VALUES
(99443001, 3, 'Infused Proto-Drake circle round (884,1491)');

DELETE FROM `waypoint_path_node` WHERE `PathId`=99443001;
INSERT INTO `waypoint_path_node` (`PathId`, `NodeId`, `PositionX`, `PositionY`, `PositionZ`) VALUES
(99443001, 0, 904, 1491, 65),
(99443001, 1, 898.14, 1505.14, 65),
(99443001, 2, 884, 1511, 65),
(99443001, 3, 869.86, 1505.14, 65),
(99443001, 4, 864, 1491, 65),
(99443001, 5, 869.86, 1476.86, 65),
(99443001, 6, 884, 1471, 65),
(99443001, 7, 898.14, 1476.86, 65);
