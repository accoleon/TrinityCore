-- Basalteous, the creature the Igneous Core quest's last objective kills: a hostile, level-scaled spawn in the
-- small cave, seen by a player whose fourth core is placed while the quest is in the log (in progress or complete).
UPDATE `creature_template` SET `faction` = 14, `AIName` = 'SmartAI', `ScriptName` = '' WHERE `entry` = 223932;
UPDATE `creature_template_difficulty` SET `ContentTuningID` = 2677, `HealthModifier` = 0.3, `DamageModifier` = 0.1, `LootID` = 223932
WHERE `Entry` = 223932 AND `DifficultyID` = 0;

DELETE FROM `creature` WHERE `guid` = 99816660;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`MovementType`) VALUES
(99816660,223932,2552,0,0,'0',0,23676,0,606.822,-1235.21,-2.39404,2.98786,60,0,0);

DELETE FROM `phase_area` WHERE `AreaId` = 14717 AND `PhaseId` = 23676;
INSERT INTO `phase_area` (`AreaId`,`PhaseId`,`Comment`) VALUES
(14717,23676,'See Basalteous in the Igneous Core cave');

-- The phase holds while the fourth core objective is credited and the quest is in progress or complete.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 26 AND `SourceGroup` = 23676 AND `SourceEntry` = 14717;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(26,23676,14717,0,0,48,0,450055,0,1,0,0,0,'','See Basalteous - fourth core placed'),
(26,23676,14717,0,0,47,0,82467,10,0,0,0,0,'','See Basalteous - Gems Are Forever in progress or complete');

-- Engaging Basalteous credits the hidden lure objective, which the sequenced kill objective waits on.
DELETE FROM `smart_scripts` WHERE `entryorguid` = 223932 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`Difficulties`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`event_param5`,`event_param_string`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`action_param4`,`action_param5`,`action_param6`,`action_param7`,`action_param_string`,`target_type`,`target_param1`,`target_param2`,`target_param3`,`target_param4`,`target_param_string`,`target_x`,`target_y`,`target_z`,`target_o`,`comment`) VALUES
(223932,0,0,0,'',4,0,100,0,0,0,0,0,0,'',33,224135,0,0,0,0,0,0,'',7,0,0,0,0,'',0,0,0,0,'Basalteous - On Aggro - Quest Credit ''Basalteous lured''');

DELETE FROM `creature_loot_template` WHERE `Entry` = 223932;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES
(223932,0,220737,100,1,1,0,1,1,'Basalteous'),
(223932,2,3008,100,0,1,0,100,150,'Basalteous'),
(223932,2,3284,100,0,1,0,1,15,'Basalteous');
