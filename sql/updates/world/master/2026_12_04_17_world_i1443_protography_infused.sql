-- Competitive Protography (66525), The Waking Shores: photograph an Infused Proto-Dragon Egg and an Infused Proto-Drake
-- with Wulferd's camera (Catalog 372815, see 2026_12_04_14_world_wulferd_camera_catalog.sql).
-- The objectives are the credit creatures 193796 "Camera Credit Infused Egg [DNT]" and 193797 "Camera Credit Infused
-- Proto-drake [DNT]"; no table in this tree or the LoreWalker TDB credits them. Inferred from the spell data and the quest:
--   conditions    -> Catalog's cone also accepts Infused Proto-Dragon Egg 193807 and Infused Proto-Drake 194200;
--   smart_scripts -> each, hit by Catalog, gives its credit creature's kill credit to the caster;
--   creature      -> one Infused Proto-Drake 194200 (unspawned template), flying a circle of radius 20 at z 65 round
--                    the guide point (884,1491) ("a large grey dragon that flies in a circle nearby"); the radius and
--                    z are inferred, the ground there is z 35-47.

UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (193807,194200);

DELETE FROM `smart_scripts` WHERE `entryorguid` IN (193807,194200) AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`Difficulties`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`event_param5`,`event_param_string`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`action_param4`,`action_param5`,`action_param6`,`action_param7`,`action_param_string`,`target_type`,`target_param1`,`target_param2`,`target_param3`,`target_param4`,`target_param_string`,`target_x`,`target_y`,`target_z`,`target_o`,`comment`) VALUES
(193807,0,0,0,'',8,0,100,0,372815,0,0,0,0,'',33,193796,0,0,0,0,0,0,NULL,7,0,0,0,0,NULL,0,0,0,0,'Infused Proto-Dragon Egg - On Spellhit Catalog - Quest Credit Camera Credit Infused Egg [DNT] to Invoker'),
(194200,0,0,0,'',8,0,100,0,372815,0,0,0,0,'',33,193797,0,0,0,0,0,0,NULL,7,0,0,0,0,NULL,0,0,0,0,'Infused Proto-Drake - On Spellhit Catalog - Quest Credit Camera Credit Infused Proto-drake [DNT] to Invoker');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry`=372815;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`ConditionStringValue1`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(13,1,372815,0,0,31,0,3,193793,0,'',0,0,0,'','Catalog - target Proto-Dragon Egg'),
(13,1,372815,0,1,31,0,3,191284,0,'',0,0,0,'','Catalog - target Optimistic Whelp'),
(13,1,372815,0,2,31,0,3,192716,0,'',0,0,0,'','Catalog - target Hungry Proto-Drake'),
(13,1,372815,0,3,31,0,3,193807,0,'',0,0,0,'','Catalog - target Infused Proto-Dragon Egg'),
(13,1,372815,0,4,31,0,3,194200,0,'',0,0,0,'','Catalog - target Infused Proto-Drake');

-- MoveType 3 is TakeOff: the drake flies the closed path.
DELETE FROM `waypoint_path` WHERE `PathId`=99443001;
INSERT INTO `waypoint_path` (`PathId`,`MoveType`,`Flags`,`Velocity`,`Comment`) VALUES (99443001,3,0,NULL,'Infused Proto-Drake circle round (884,1491)');
DELETE FROM `waypoint_path_node` WHERE `PathId`=99443001;
INSERT INTO `waypoint_path_node` (`PathId`,`NodeId`,`PositionX`,`PositionY`,`PositionZ`,`Orientation`,`Delay`) VALUES
(99443001,0,904.00,1491.00,65,NULL,0),
(99443001,1,898.14,1505.14,65,NULL,0),
(99443001,2,884.00,1511.00,65,NULL,0),
(99443001,3,869.86,1505.14,65,NULL,0),
(99443001,4,864.00,1491.00,65,NULL,0),
(99443001,5,869.86,1476.86,65,NULL,0),
(99443001,6,884.00,1471.00,65,NULL,0),
(99443001,7,898.14,1476.86,65,NULL,0);

DELETE FROM `creature` WHERE `guid`=99466523;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(99466523,194200,2444,0,0,'0',0,0,0,-1,0,0,904,1491,65,1.57,120,0,0,NULL,2,NULL,NULL,NULL,NULL,'',NULL,0);
DELETE FROM `creature_addon` WHERE `guid`=99466523;
INSERT INTO `creature_addon` (`guid`,`PathId`,`mount`,`MountCreatureID`,`StandState`,`AnimTier`,`VisFlags`,`SheathState`,`PvPFlags`,`emote`,`aiAnimKit`,`movementAnimKit`,`meleeAnimKit`,`visibilityDistanceType`,`auras`) VALUES
(99466523,99443001,0,0,0,3,0,1,0,0,0,0,0,0,'');
