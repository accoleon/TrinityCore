-- Professional Protography (66527), The Waking Shores: jump on the Vertical Enhancement Apparatus (credit 193865
-- "[DNT] Kill Credit: Used Trampoline", an optional objective) to reach the pillar top, then photograph the Slumbering
-- Proto-Dragon 193868 with Wulferd's camera (Catalog 372815, see 2026_12_04_14_world_wulferd_camera_catalog.sql) for
-- credit 193863 "[DNT] Kill Credit: Camera Credit Big Dragon". The dragon then knocks the photographer off the pillar.
-- The camera spot credits 193886-193888 are optional and hidden objectives; nothing here gives them.
--
-- gameobject       -> the spring 376894 and its stabilizer 379038, positions and rotations from the LoreWalker TDB.
-- areatrigger      -> a serverside sphere (radius 4, inferred) on the spring, scripted by
--                     at_waking_shores_vertical_enhancement_apparatus: a player on 66527 gets 193865 and is jumped
--                     to the pillar top.
-- smart_scripts    -> inferred from the quest text and the guide: the dragon stays passive (asleep); Catalog on it
--                     credits 193863 to the photographer, who then casts Knockback Big [DNT] 372792 (KNOCK_BACK 18/10,
--                     players within 20 yd) and is thrown off the pillar. Cast by the dragon, 372792 hits no player
--                     (inferred cause: line of sight from the dragon's position, which sits in the pillar's rock).
-- conditions       -> Catalog's cone also accepts the dragon; Knockback Big hits players only.

SET @GO := 99444401;
SET @AT := 99444401;

DELETE FROM `gameobject` WHERE `guid` IN (@GO, @GO+1);
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(@GO,   376894,2444,13644,13733,'0',0,0,0,-1,936.255,1548.1,45.2996,1.69246,0.0865135,0.0977364,0.742382,0.657139,7200,255,1,'',NULL,0),
(@GO+1, 379038,2444,13644,13733,'0',0,0,0,-1,936.521,1548.38,45.1986,6.00893,0,0,-0.136698,0.990613,7200,255,1,'',NULL,0);

DELETE FROM `areatrigger_template` WHERE `Id` = @AT AND `IsCustom` = 1;
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`, `Flags`, `VerifiedBuild`) VALUES (@AT, 1, 1, 0);
DELETE FROM `areatrigger_create_properties` WHERE `Id` = @AT AND `IsCustom` = 1;
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Flags`, `MoveCurveId`, `ScaleCurveId`, `MorphCurveId`, `FacingCurveId`, `AnimId`, `AnimKitId`, `DecalPropertiesId`, `SpellForVisuals`, `TimeToTargetScale`, `Shape`, `ShapeData0`, `ShapeData1`, `ShapeData2`, `ShapeData3`, `ShapeData4`, `ShapeData5`, `ShapeData6`, `ShapeData7`, `ScriptName`, `VerifiedBuild`) VALUES
(@AT, 1, @AT, 1, 0, 0, 0, 0, 0, -1, 0, 0, NULL, 0, 0, 4, 4, 0, 0, 0, 0, 0, 0, '', 0);
DELETE FROM `areatrigger` WHERE `SpawnId` = @AT;
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `SpawnDifficulties`, `PosX`, `PosY`, `PosZ`, `Orientation`, `PhaseUseFlags`, `PhaseId`, `PhaseGroup`, `ScriptName`, `Comment`, `VerifiedBuild`) VALUES
(@AT, @AT, 1, 2444, '0', 936.255, 1548.1, 45.3, 0, 0, 0, 0, 'at_waking_shores_vertical_enhancement_apparatus', 'Vertical Enhancement Apparatus - launch to the pillar top, credit 193865 (66527)', 0);

UPDATE `creature_template` SET `AIName` = 'SmartAI', `ScriptName` = '' WHERE `entry` = 193868;
DELETE FROM `smart_scripts` WHERE `entryorguid` = 193868 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`Difficulties`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`event_param5`,`event_param_string`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`action_param4`,`action_param5`,`action_param6`,`action_param7`,`action_param_string`,`target_type`,`target_param1`,`target_param2`,`target_param3`,`target_param4`,`target_param_string`,`target_x`,`target_y`,`target_z`,`target_o`,`comment`) VALUES
(193868,0,0,0,'',63,0,100,0,0,0,0,0,0,'',8,0,0,0,0,0,0,0,NULL,1,0,0,0,0,NULL,0,0,0,0,'Slumbering Proto-Dragon - On Just Created - Set Reactstate Passive'),
(193868,0,1,0,'',25,0,100,0,0,0,0,0,0,'',8,0,0,0,0,0,0,0,NULL,1,0,0,0,0,NULL,0,0,0,0,'Slumbering Proto-Dragon - On Reset - Set Reactstate Passive'),
(193868,0,2,3,'',8,0,100,0,372815,0,0,0,0,'',33,193863,0,0,0,0,0,0,NULL,7,0,0,0,0,NULL,0,0,0,0,'Slumbering Proto-Dragon - On Spellhit Catalog - Quest Credit Camera Credit Big Dragon [DNT] to Invoker'),
(193868,0,3,0,'',61,0,100,0,0,0,0,0,0,'',134,372792,2,0,0,0,0,0,NULL,7,0,0,0,0,NULL,0,0,0,0,'Slumbering Proto-Dragon - Linked - Invoker Cast Knockback Big [DNT]');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry`=372815 AND `ConditionTypeOrReference`=31 AND `ConditionValue2`=193868;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`ConditionStringValue1`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(13,1,372815,0,5,31,0,3,193868,0,'',0,0,0,'','Catalog - target Slumbering Proto-Dragon');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry`=372792;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`ConditionStringValue1`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(13,1,372792,0,0,31,0,4,0,0,'',0,0,0,'','Knockback Big [DNT] - target players');
