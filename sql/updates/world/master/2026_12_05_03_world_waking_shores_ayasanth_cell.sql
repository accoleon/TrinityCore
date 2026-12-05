-- Worldbreaker Cell (375887) holding Ayasanth (196319) at Smoldering Perch, The Waking Shores, for quest
-- 65782 'Under Lock and Key'. Its lock (3402) names Unlocking (367879), whose reagent is the
-- Worldbreaker Cell Key (190612) the Worldbreaker Guards drop. The unlocked cell credits objective
-- 423353 (Ayasanth's cell unlocked, credit 185628) to its opener.
SET @OGUID := 99470027;
DELETE FROM `gameobject` WHERE `guid`=@OGUID;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`PhaseId`,`PhaseGroup`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`VerifiedBuild`) VALUES
(@OGUID,375887,2444,0,0,'0',0,0,2892.47,1668.57,122.134,2.97378,0,0,0.996482,0.0838082,120,255,1,0);

UPDATE `gameobject_template` SET `AIName`='SmartGameObjectAI' WHERE `entry`=375887;
DELETE FROM `smart_scripts` WHERE `entryorguid`=375887 AND `source_type`=1;
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`event_param5`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`action_param4`,`action_param5`,`action_param6`,`target_type`,`target_param1`,`target_param2`,`target_param3`,`target_param4`,`target_x`,`target_y`,`target_z`,`target_o`,`comment`) VALUES
(375887,1,0,0,64,0,100,0,1,0,0,0,0,33,185628,0,0,0,0,0,7,0,0,0,0,0,0,0,0,'Worldbreaker Cell - On used - Quest credit ''Ayasanth''s cell unlocked'' (185628)');
