-- Den of Nalorakk (map 2825): Thornclaw Gatherer 241813 Rotten Supplies (Mythic+ reference Rq8vjW6TXLaMwYPA#1).
-- Each Gatherer hits one random player with Rotten Supplies 1297699 (Nature damage) about 7-13 s after the pull, then every
-- 17-18.2 s (the reference's packs of 6 and 4 Gatherers: one hit per Gatherer per 17.0-18.2 s cycle, first cycle 7.9-9.4 s
-- after the pack's first event). The hit leaves Rotten Ground 1297700 (areatrigger 43133, 20 s) at the player; the players
-- inside it have Rotten Ground 1297701 (periodic Nature, 1 s), removed when they leave (the template's CAST action).
UPDATE `creature_template` SET `AIName`='SmartAI', `ScriptName`='' WHERE `entry`=241813;
DELETE FROM `smart_scripts` WHERE `entryorguid`=241813 AND `source_type`=0 AND `id` IN (0,1);
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`Difficulties`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`event_param5`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`target_type`,`target_param1`,`target_param2`,`comment`) VALUES
(241813,0,0,0,'',0,0,100,0,7000,13000,17000,18200,0,11,1297699,0,0,5,0,1,'Thornclaw Gatherer - In Combat - Cast ''Rotten Supplies'' on a random player (reference: 106 hits, one per Gatherer every 17.0-18.2 s)'),
(241813,0,1,0,'',31,0,100,0,1297699,0,0,0,0,11,1297700,2,0,7,0,0,'Thornclaw Gatherer - On Rotten Supplies hit - Cast ''Rotten Ground'' (areatrigger 43133) at the player');

DELETE FROM `areatrigger_create_properties` WHERE `IsCustom`=0 AND `Id`=43133;
DELETE FROM `areatrigger_template` WHERE `IsCustom`=0 AND `Id`=43133;
DELETE FROM `areatrigger_template_actions` WHERE `IsCustom`=0 AND `AreaTriggerId`=43133;
INSERT INTO `areatrigger_template` (`Id`,`IsCustom`,`Flags`,`VerifiedBuild`) VALUES
(43133,0,0,0);
-- Action 0 = AREATRIGGER_ACTION_CAST, target 2 = AREATRIGGER_ACTION_USER_ENEMY.
INSERT INTO `areatrigger_template_actions` (`AreaTriggerId`,`IsCustom`,`ActionType`,`ActionParam`,`TargetType`) VALUES
(43133,0,0,1297701,2);
-- A 4 yd sphere: the client data carries no shape for it.
INSERT INTO `areatrigger_create_properties` (`Id`,`IsCustom`,`AreaTriggerId`,`IsAreatriggerCustom`,`Flags`,`MoveCurveId`,`ScaleCurveId`,`MorphCurveId`,`FacingCurveId`,`AnimId`,`AnimKitId`,`DecalPropertiesId`,`SpellForVisuals`,`TimeToTargetScale`,`Shape`,`ShapeData0`,`ShapeData1`,`ShapeData2`,`ShapeData3`,`ShapeData4`,`ShapeData5`,`ShapeData6`,`ShapeData7`,`ScriptName`,`VerifiedBuild`) VALUES
(43133,0,43133,0,0,0,0,0,0,-1,0,0,NULL,0,0,4,4,0,0,0,0,0,0,'',0);
