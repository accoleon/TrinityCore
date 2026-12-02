-- Den of Nalorakk (map 2825): abilities of the dream-stretch trash. Timings: Warcraft Logs Mythic+ (the only logged
-- difficulty), used for every difficulty. Scripts: den_of_nalorakk.cpp.
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (241869,241872,241874,241876,241911,250478) AND `ScriptName`='';
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (241869,241872,241874,241876,241911,250478) AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`Difficulties`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`event_param5`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`target_type`,`target_param1`,`comment`) VALUES
(241869,0,0,0,'',0,0,100,0,3500,15000,28000,33500,0,11,1240280,0,0,1,0,'Avatar of Determination - In Combat - Cast ''Pulverize'' (mythic+ logs n 164 casts/57 units; mdt,db2,wcl,wowhead)'),
(241869,0,1,0,'',0,0,100,0,0,10500,16500,24000,0,11,1241463,0,0,1,0,'Avatar of Determination - In Combat - Cast ''Glacial Tomb'' (mythic+ logs n 246 casts/57 units; mdt,db2,wcl,wowhead)'),
(241872,0,0,0,'',0,0,100,0,0,8000,26500,30000,0,11,1309919,0,0,1,0,'Frigid Mauler - In Combat - Cast ''Frigid Roar'' (mythic+ logs n 1009 casts/238 units; mdt,littlewigs,dbm,db2,wcl,wowhead)'),
(241874,0,0,0,'',4,0,100,0,0,0,0,0,0,11,1241226,0,0,1,0,'Frostfang - On Aggro - Cast ''Bloodrush'' (mythic+ logs n 498 casts/496 units; mdt,db2,wcl,wowhead)'),
(241876,0,0,0,'',0,0,100,0,0,9500,18000,21500,0,11,1239860,0,0,6,0,'Glacial Revenant - In Combat - Cast ''Cryo Surge'' (mythic+ logs n 327 casts/82 units; mdt,littlewigs,db2,wcl,wowhead)'),
(241876,0,1,0,'',6,0,100,0,0,0,0,0,0,11,1266178,2,0,1,0,'Glacial Revenant - On Death - Cast ''Snowdrift'' (triggered: the caster is dead) (mythic+ logs n 82 casts/82 units; mdt,db2,wcl,wowhead)'),
(241911,0,0,0,'',0,0,100,0,0,9500,18000,23000,0,11,1296518,0,0,1,0,'Terra Rumbler - In Combat - Cast ''Rumbling Ward'' (mythic+ logs n 463 casts/60 units; mdt,db2,wcl,wowhead)'),
(250478,0,0,0,'',4,0,100,0,0,0,0,0,0,11,1309947,0,0,1,0,'The Winter Squall - On Aggro - Cast ''Harsh Winter'' (mythic+ logs n 30 casts/30 units; mdt,db2,wcl,wowhead)');

-- Frostfang's passive Frostbite 1265402 (PROC_TRIGGER_SPELL -> 1265400; SpellAuraOptions ProcChance 20, ProcTypeMask 4 =
-- melee auto attack). SpellMgr::LoadSpellProcs generates its proc entry from the DB2 proc flags, so no `spell_proc` row.
DELETE FROM `creature_template_addon` WHERE `entry`=241874;
INSERT INTO `creature_template_addon` (`entry`,`PathId`,`mount`,`MountCreatureID`,`StandState`,`AnimTier`,`VisFlags`,`SheathState`,`PvPFlags`,`emote`,`aiAnimKit`,`movementAnimKit`,`meleeAnimKit`,`visibilityDistanceType`,`auras`) VALUES
(241874,0,0,0,0,0,0,1,0,0,0,0,0,0,'1265402');

-- Glacial Tomb 246591 (summoned on each encased player by 1241464's linked summon 1241468, SummonProperties 64: Faction 0,
-- no UseSummonerFaction) keeps its template faction when summoned (TempSummon::InitStats): 35 made it unattackable.
UPDATE `creature_template` SET `faction`=16, `ScriptName`='npc_den_of_nalorakk_glacial_tomb' WHERE `entry`=246591;

-- Glacial Tomb 1241463 (dummy), Cryo Surge 1239860 (periodic dummy), Snowdrift 1266178 (ground destination), Poison Spear
-- Volley 1246986 (dummy).
DELETE FROM `spell_script_names` WHERE `spell_id` IN (1241463,1239860,1266178,1246986);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1241463, 'spell_den_of_nalorakk_glacial_tomb'),
(1239860, 'spell_den_of_nalorakk_cryo_surge'),
(1266178, 'spell_den_of_nalorakk_snowdrift'),
(1246986, 'spell_den_of_nalorakk_poison_spear_volley');

-- Areatriggers (sphere, ShapeData0/1 = radius); no DB2 AreaTrigger row exists for them, so the rows are ours (IsCustom 0,
-- the ids the DB2 spells name).
--   40505 Snowdrift (1266178, the Glacial Revenant's death, 20 s): 5 yd, as the Sentinel of Winter's Snowdrift 37676.
--   44242 Harsh Winter (1309947, on The Winter Squall): 10 yd, the value of Harsh Winter 1309951 effect 2 (dummy); a retail
--         video (youtu.be/gNJ-3-6k75A, 6:36) shows a cloud of about that size, and players stand inside it beside the Squall
--         to hit it. Units inside get 1309951 (INTERFERE_ENEMY_TARGETING / INTERFERE_ALL_TARGETING: no targeting into or out
--         of the cloud) and players also 1309964 (at_den_of_nalorakk_harsh_winter).
DELETE FROM `areatrigger_create_properties` WHERE `IsCustom`=0 AND `Id` IN (40505,44242);
DELETE FROM `areatrigger_template` WHERE `IsCustom`=0 AND `Id` IN (40505,44242);
INSERT INTO `areatrigger_template` (`Id`,`IsCustom`,`Flags`,`VerifiedBuild`) VALUES
(40505,0,0,0),(44242,0,0,0);
INSERT INTO `areatrigger_create_properties` (`Id`,`IsCustom`,`AreaTriggerId`,`IsAreatriggerCustom`,`Flags`,`MoveCurveId`,`ScaleCurveId`,`MorphCurveId`,`FacingCurveId`,`AnimId`,`AnimKitId`,`DecalPropertiesId`,`SpellForVisuals`,`TimeToTargetScale`,`Shape`,`ShapeData0`,`ShapeData1`,`ShapeData2`,`ShapeData3`,`ShapeData4`,`ShapeData5`,`ShapeData6`,`ShapeData7`,`ScriptName`,`VerifiedBuild`) VALUES
(40505,0,40505,0,0,0,0,0,0,-1,0,0,NULL,0,0,5,5,0,0,0,0,0,0,'at_den_of_nalorakk_snowdrift',0),
(44242,0,44242,0,0,0,0,0,0,-1,0,0,NULL,0,0,10,10,0,0,0,0,0,0,'at_den_of_nalorakk_harsh_winter',0);
