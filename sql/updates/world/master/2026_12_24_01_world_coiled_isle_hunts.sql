-- Prey hunts of the Coiled Isle: Janoa the Fang, Kursak the Coiled, Batani the Scaled and Kadani the Claw, Nightmare only,
-- and the thirty Hard hunts on the isle.
DELETE FROM `prey_hunt_zone` WHERE `Zone`=5;
INSERT INTO `prey_hunt_zone` (`Zone`,`MapID`,`AreaID`,`Comment`) VALUES (5,0,16365,'The Coiled Isle');

DELETE FROM `phase_area` WHERE `PhaseId`=169 AND `AreaId`=16365;
INSERT INTO `phase_area` (`AreaId`,`PhaseId`,`Comment`) VALUES (16365,169,'The Coiled Isle - Prey hunt, final part');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=169 AND `SourceEntry`=16365;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(26,169,16365,0,0,1,0,1259096,0,0,0,0,0,'','Apply phase 169 if has aura 1259096 (Final Strike)');

-- The four hunts: the final fight stands where every Nightmare hunt of the zone ends; on the isle at 50.77, 67.75 of UiMap 2512.
-- The Envenomed Trap is paired by its theme, an estimate.
DELETE FROM `prey_hunt_target` WHERE `QuestID` BETWEEN 95021 AND 95024;
INSERT INTO `prey_hunt_target` (`QuestID`,`Zone`,`Difficulty`,`TargetIndex`,`CrystalX`,`CrystalY`,`CrystalZ`,`CrystalEntry`,`TargetEntry`,`AmbusherEntry`,`TrapEntry`,`Comment`)
SELECT t.`QuestID`, p.`Zone`, 3, t.`Idx`, p.`X`, p.`Y`, p.`Z`, 249029, t.`TargetEntry`, t.`AmbusherEntry`, 268072, CONCAT(t.`Name`,' (Nightmare), ',z.`Comment`)
FROM (
    SELECT 95021 AS `QuestID`,31 AS `Idx`,261346 AS `TargetEntry`,268756 AS `AmbusherEntry`,'Janoa the Fang' AS `Name`
    UNION ALL SELECT 95022,32,268430,268757,'Kursak the Coiled'
    UNION ALL SELECT 95023,33,261349,268758,'Batani the Scaled'
    UNION ALL SELECT 95024,34,268431,268759,'Kadani the Claw'
) t
JOIN (
    SELECT 1 AS `Zone`,4730 AS `X`,-4923 AS `Y`,99 AS `Z`
    UNION ALL SELECT 2,7328,-6481,11
    UNION ALL SELECT 3,-481,1265,1419
    UNION ALL SELECT 4,2770,-1301,-477
    UNION ALL SELECT 5,4896,-11462,149.6
) p
JOIN `prey_hunt_zone` z ON z.`Zone`=p.`Zone`;

-- Hard hunts on the isle: the adventure map shows two places, near 6100, -10600 and 5900, -12150. The client data has no
-- crystal point for them, so the points are estimates: the nearest walkable places with a known spawn. Targets with an odd
-- index take the first place, the others the second.
DELETE FROM `prey_hunt_target` WHERE `Zone`=5 AND `Difficulty`=2;
INSERT INTO `prey_hunt_target` (`QuestID`,`Zone`,`Difficulty`,`TargetIndex`,`CrystalX`,`CrystalY`,`CrystalZ`,`CrystalEntry`,`TargetEntry`,`AmbusherEntry`,`TrapEntry`,`Comment`)
SELECT t.`QuestID`, 5, 2, t.`TargetIndex`, IF(t.`TargetIndex`%2=1,5996.94,5815.43), IF(t.`TargetIndex`%2=1,-10943.7,-12165.2), IF(t.`TargetIndex`%2=1,174.17,127.52),
    t.`CrystalEntry`, t.`TargetEntry`, t.`AmbusherEntry`, t.`TrapEntry`, LEFT(CONCAT(c.`name`,' (Hard), The Coiled Isle'),64)
FROM (SELECT * FROM `prey_hunt_target` WHERE `Zone`=1 AND `Difficulty`=2) t
JOIN `creature_template` c ON c.`entry`=t.`TargetEntry`;

-- Their rewards are those of the other Nightmare hunts.
DELETE FROM `prey_reward_hunt` WHERE `QuestID` BETWEEN 95021 AND 95024;
INSERT INTO `prey_reward_hunt` (`QuestID`,`Difficulty`) VALUES (95021,3),(95022,3),(95023,3),(95024,3);

-- Trap and ambushers are used by a spellclick of the hunter: 1242005 disarms, 1260432 is Riposte.
UPDATE `creature_template` SET `npcflag`=`npcflag`|16777216 WHERE `entry`=268072;
DELETE FROM `npc_spellclick_spells` WHERE `npc_entry`=268072 OR `npc_entry` BETWEEN 268756 AND 268759;
INSERT INTO `npc_spellclick_spells` (`npc_entry`,`spell_id`,`cast_flags`,`user_type`) VALUES
(268072,1242005,1,0),
(268756,1260432,1,0),
(268757,1260432,1,0),
(268758,1260432,1,0),
(268759,1260432,1,0);

UPDATE `creature_template` SET `faction`=16, `AIName`='SmartAI', `ScriptName`='npc_prey_target' WHERE `entry` IN (261346,261349,268430,268431,268756,268757,268758,268759);
UPDATE `creature_template_difficulty` SET `ContentTuningID`=5236 WHERE `DifficultyID`=0 AND `Entry` IN (261346,261349,268430,268431);
UPDATE `creature_template_difficulty` SET `ContentTuningID`=5224 WHERE `DifficultyID`=0 AND `Entry` BETWEEN 268756 AND 268759;

-- Abilities and first casts are read from the cast bars of one recorded fight per target. Repeat times seen once, and all
-- times of the ambushers, are estimates.
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (261346,261349,268430,268431,268756,268757,268758,268759);
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`Difficulties`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`event_param5`,`event_param_string`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`action_param4`,`action_param5`,`action_param6`,`action_param7`,`action_param_string`,`target_type`,`target_param1`,`target_param2`,`target_param3`,`target_param4`,`target_param_string`,`target_x`,`target_y`,`target_z`,`target_o`,`comment`) VALUES
(261346,0,0,0,'',4,0,100,0,0,0,0,0,0,'',1,0,0,0,0,0,0,0,NULL,7,0,0,0,0,NULL,0,0,0,0,'Janoa the Fang - On Aggro - Say Line 0'),
(261346,0,1,0,'',0,0,100,0,4000,5000,8000,9000,0,'',11,1287295,0,0,0,0,0,0,NULL,2,0,0,0,0,NULL,0,0,0,0,'Janoa the Fang - In Combat - Cast ''Viperlash Blade'''),
(261346,0,2,0,'',0,0,100,0,16000,17000,25000,30000,0,'',11,1287195,0,0,0,0,0,0,NULL,1,0,0,0,0,NULL,0,0,0,0,'Janoa the Fang - In Combat - Cast ''Noxious Spitfall'''),
(261346,0,3,0,'',0,0,100,0,20000,21000,25000,30000,0,'',11,1287316,0,0,0,0,0,0,NULL,1,0,0,0,0,NULL,0,0,0,0,'Janoa the Fang - In Combat - Cast ''Venom Dash'''),
(268430,0,0,0,'',4,0,100,0,0,0,0,0,0,'',1,0,0,0,0,0,0,0,NULL,7,0,0,0,0,NULL,0,0,0,0,'Kursak the Coiled - On Aggro - Say Line 0'),
(268430,0,1,0,'',0,0,100,0,4000,5000,8000,9000,0,'',11,1287295,0,0,0,0,0,0,NULL,2,0,0,0,0,NULL,0,0,0,0,'Kursak the Coiled - In Combat - Cast ''Viperlash Blade'''),
(268430,0,2,0,'',0,0,100,0,21000,23000,25000,30000,0,'',11,1287316,0,0,0,0,0,0,NULL,1,0,0,0,0,NULL,0,0,0,0,'Kursak the Coiled - In Combat - Cast ''Venom Dash'''),
(268430,0,3,0,'',0,0,100,0,29000,31000,25000,30000,0,'',11,1287195,0,0,0,0,0,0,NULL,1,0,0,0,0,NULL,0,0,0,0,'Kursak the Coiled - In Combat - Cast ''Noxious Spitfall'''),
(261349,0,0,0,'',4,0,100,0,0,0,0,0,0,'',1,0,0,0,0,0,0,0,NULL,7,0,0,0,0,NULL,0,0,0,0,'Batani the Scaled - On Aggro - Say Line 0'),
(261349,0,1,0,'',0,0,100,0,5500,6500,10000,16000,0,'',11,1287004,0,0,0,0,0,0,NULL,1,0,0,0,0,NULL,0,0,0,0,'Batani the Scaled - In Combat - Cast ''Poison Bolt'''),
(261349,0,2,0,'',0,0,100,0,13500,14500,22000,24000,0,'',11,1288076,0,0,0,0,0,0,NULL,1,0,0,0,0,NULL,0,0,0,0,'Batani the Scaled - In Combat - Cast ''Poison Tide'''),
(261349,0,3,0,'',0,0,100,0,25000,27000,30000,35000,0,'',11,1287675,0,0,0,0,0,0,NULL,1,0,0,0,0,NULL,0,0,0,0,'Batani the Scaled - In Combat - Cast ''Loa''s Thirst'''),
(268431,0,0,0,'',4,0,100,0,0,0,0,0,0,'',1,0,0,0,0,0,0,0,NULL,7,0,0,0,0,NULL,0,0,0,0,'Kadani the Claw - On Aggro - Say Line 0'),
(268431,0,1,0,'',0,0,100,0,4000,5000,10000,16000,0,'',11,1287004,0,0,0,0,0,0,NULL,1,0,0,0,0,NULL,0,0,0,0,'Kadani the Claw - In Combat - Cast ''Poison Bolt'''),
(268431,0,2,0,'',0,0,100,0,7000,8000,22000,24000,0,'',11,1288076,0,0,0,0,0,0,NULL,1,0,0,0,0,NULL,0,0,0,0,'Kadani the Claw - In Combat - Cast ''Poison Tide'''),
(268431,0,3,0,'',0,0,100,0,21500,22500,30000,35000,0,'',11,1287675,0,0,0,0,0,0,NULL,1,0,0,0,0,NULL,0,0,0,0,'Kadani the Claw - In Combat - Cast ''Loa''s Thirst'''),
(268756,0,0,0,'',0,0,100,0,4000,5000,8000,9000,0,'',11,1287295,0,0,0,0,0,0,NULL,2,0,0,0,0,NULL,0,0,0,0,'Janoa the Fang (ambush) - In Combat - Cast ''Viperlash Blade'''),
(268757,0,0,0,'',0,0,100,0,4000,5000,8000,9000,0,'',11,1287295,0,0,0,0,0,0,NULL,2,0,0,0,0,NULL,0,0,0,0,'Kursak the Coiled (ambush) - In Combat - Cast ''Viperlash Blade'''),
(268758,0,0,0,'',0,0,100,0,4000,5000,8000,10000,0,'',11,1287004,0,0,0,0,0,0,NULL,1,0,0,0,0,NULL,0,0,0,0,'Batani the Scaled (ambush) - In Combat - Cast ''Poison Bolt'''),
(268759,0,0,0,'',0,0,100,0,4000,5000,8000,10000,0,'',11,1287004,0,0,0,0,0,0,NULL,1,0,0,0,0,NULL,0,0,0,0,'Kadani the Claw (ambush) - In Combat - Cast ''Poison Bolt''');

-- The line each target says when it appears, read from the recordings
DELETE FROM `creature_text` WHERE `CreatureID` IN (261346,261349,268430,268431);
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Language`,`Probability`,`Emote`,`Duration`,`Sound`,`BroadcastTextId`,`TextRange`,`comment`) VALUES
(261346,0,0,'You will die...',12,0,100,0,0,0,0,0,'Janoa the Fang - appears'),
(268430,0,0,'You are in my clutches!',12,0,100,0,0,0,0,0,'Kursak the Coiled - appears'),
(261349,0,0,'A single prick will do...',12,0,100,0,0,0,0,0,'Batani the Scaled - appears'),
(268431,0,0,'Cornered but not beaten...',12,0,100,0,0,0,0,0,'Kadani the Claw - appears');

-- Ground effects: Corrosive Venom lasts in the pool, Venom Dash strikes whom the charge passes, Poison Tide stays as wide as
-- its impact. The radii of the first two are estimates, 4 and 3 yd.
DELETE FROM `areatrigger_template_actions` WHERE `IsCustom`=0 AND `AreaTriggerId` IN (42090,42101,42178);
DELETE FROM `areatrigger_create_properties` WHERE `IsCustom`=0 AND `Id` IN (42090,42101,42178);
DELETE FROM `areatrigger_template` WHERE `IsCustom`=0 AND `Id` IN (42090,42101,42178);
INSERT INTO `areatrigger_template` (`Id`,`IsCustom`,`Flags`,`VerifiedBuild`) VALUES (42090,0,0,0),(42101,0,0,0),(42178,0,0,0);
INSERT INTO `areatrigger_create_properties` (`Id`,`IsCustom`,`AreaTriggerId`,`IsAreatriggerCustom`,`Flags`,`AnimId`,`SpellForVisuals`,`TimeToTargetScale`,`Shape`,`ShapeData0`,`ShapeData1`,`ScriptName`,`VerifiedBuild`) VALUES
(42090,0,42090,0,0,-1,1287224,0,0,4,4,'',0),
(42101,0,42101,0,0,-1,1287314,0,0,3,3,'',0),
(42178,0,42178,0,0,-1,1288083,0,0,4,4,'',0);
INSERT INTO `areatrigger_template_actions` (`AreaTriggerId`,`IsCustom`,`ActionType`,`ActionParam`,`TargetType`) VALUES
(42090,0,1,1287232,2),
(42101,0,0,1287315,2),
(42178,0,1,1288086,2);

DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_prey_poison_bolt','spell_prey_noxious_spitfall','spell_prey_venom_dash_cast','spell_prey_venom_dash','spell_prey_poison_tide_cast','spell_prey_poison_tide');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(1287004,'spell_prey_poison_bolt'),
(1287195,'spell_prey_noxious_spitfall'),
(1287316,'spell_prey_venom_dash_cast'),
(1287312,'spell_prey_venom_dash'),
(1288076,'spell_prey_poison_tide_cast'),
(1288078,'spell_prey_poison_tide');

-- The spells that name "players" as their targets
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry` IN (1287004,1287195,1287224,1287312);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(13,1,1287004,0,0,31,0,4,0,0,0,0,0,'','Poison Bolt targets players'),
(13,1,1287195,0,0,31,0,4,0,0,0,0,0,'','Noxious Spitfall targets players'),
(13,1,1287224,0,0,31,0,4,0,0,0,0,0,'','Noxious Spitfall hits players'),
(13,1,1287312,0,0,31,0,4,0,0,0,0,0,'','Venom Dash targets players');
