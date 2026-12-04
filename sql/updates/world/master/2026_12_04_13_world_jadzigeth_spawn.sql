-- Cut Off the Head (66123), The Waking Shores: "Defeat Jadzigeth in the Frostflash Enclave."
--
-- Objective 427121 is a kill of Jadzigeth 188447, but Jadzigeth has no spawn and a friendly (faction 35) template with
-- no AI, so the quest cannot be completed. The rows below come from the LoreWalker TDB:
--   creature 707674        -> spawn at (959.71, 370.104, 103.788) on map 2444, area 13730, phase 20360, respawn 120 s
--   creature_template      -> faction 14, unit_flags 67108864, unit_flags2 2048, speed_run = 1.57143, AIName SmartAI
--   creature_template_difficulty -> StaticFlags1 268435456 (CREATURE_STATIC_FLAG_CAN_SWIM)
--   creature_template_addon -> aura 391254 (Hearty)
--   smart_scripts          -> in combat every 27-30 s (first after 5-20 s) cast 392724 Frigid Spit on the victim
--   phase_area / phase_name / conditions -> phase 20360 "Training Wings" in area 13730 while 66123 is incomplete
--
-- Adapted, not copied:
--   the spawn takes the guid after this tree's highest creature guid (99466521) and VerifiedBuild 0 (the mine row
--   carries the creature entry in that column);
--   the mine has the same timed cast twice (ids 10000 and 10001); one row (id 0) is kept;
--   HealthModifier/DamageModifier and LootID stay as this tree has them (the mine has 1.2/0.1 and loot 188447).

UPDATE `creature_template` SET `faction`=14, `unit_flags`=67108864, `unit_flags2`=2048, `speed_run`=1.57143, `AIName`='SmartAI' WHERE `entry`=188447;

UPDATE `creature_template_difficulty` SET `StaticFlags1`=268435456 WHERE `Entry`=188447 AND `DifficultyID` IN (0,1);

DELETE FROM `creature_template_addon` WHERE `entry`=188447;
INSERT INTO `creature_template_addon` (`entry`,`PathId`,`mount`,`MountCreatureID`,`StandState`,`AnimTier`,`VisFlags`,`SheathState`,`PvPFlags`,`emote`,`aiAnimKit`,`movementAnimKit`,`meleeAnimKit`,`visibilityDistanceType`,`auras`) VALUES
(188447,0,0,0,0,0,0,1,0,0,0,0,0,0,'391254');

DELETE FROM `smart_scripts` WHERE `entryorguid`=188447 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`Difficulties`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`event_param5`,`event_param_string`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`action_param4`,`action_param5`,`action_param6`,`action_param7`,`action_param_string`,`target_type`,`target_param1`,`target_param2`,`target_param3`,`target_param4`,`target_param_string`,`target_x`,`target_y`,`target_z`,`target_o`,`comment`) VALUES
(188447,0,0,0,'',0,0,100,0,5000,20000,27000,30000,0,'',11,392724,0,0,0,0,0,0,NULL,2,0,0,0,0,NULL,0,0,0,0,'Jadzigeth - In Combat - Cast Frigid Spit on Victim');

DELETE FROM `creature` WHERE `guid`=99466521;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(99466521,188447,2444,13644,13730,'0',0,20360,0,-1,0,0,959.71,370.104,103.788,5.25907,120,0,0,NULL,0,NULL,NULL,NULL,NULL,'',NULL,0);

DELETE FROM `phase_name` WHERE `ID`=20360;
INSERT INTO `phase_name` (`ID`,`Name`) VALUES (20360,'Training Wings');

DELETE FROM `phase_area` WHERE `AreaId`=13730 AND `PhaseId`=20360;
INSERT INTO `phase_area` (`AreaId`,`PhaseId`,`Comment`) VALUES (13730,20360,'Training Wings');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=20360 AND `SourceEntry`=13730;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`ConditionStringValue1`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(26,20360,13730,0,0,47,0,66123,8,0,'',0,0,0,'','Training Wings - Cut Off the Head (66123) incomplete');
