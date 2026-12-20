-- Den of Nalorakk (map 2825): Loa Speaker Nanea's trial abilities and the Bonded Beasttamer's Reposition (Mythic+ logs).
-- Nanea 244889 (npc_den_of_nalorakk_loa_speaker_nanea): Earthquake 1296722 picks two players (spell_den_of_nalorakk_earthquake),
-- each gets Earthquake 1247366: areatrigger 38933 (30 s) that gives the players inside Earthquake 1247367
-- (at_den_of_nalorakk_earthquake). Volatile Totem 1309925 summons three Volatile Totems 272074 (1309924) around her
-- (spell_den_of_nalorakk_volatile_totem); the totem's periodic aura 1309932 has no trigger spell in its data and sends Volatile
-- Flames 1309931 every 2.5 s (spell_den_of_nalorakk_volatile_flames).
DELETE FROM `spell_script_names` WHERE `spell_id` IN (1296722,1309925,1309932);
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(1296722,'spell_den_of_nalorakk_earthquake'),
(1309925,'spell_den_of_nalorakk_volatile_totem'),
(1309932,'spell_den_of_nalorakk_volatile_flames');

DELETE FROM `areatrigger_create_properties` WHERE `IsCustom`=0 AND `Id`=38933;
DELETE FROM `areatrigger_template` WHERE `IsCustom`=0 AND `Id`=38933;
INSERT INTO `areatrigger_template` (`Id`,`IsCustom`,`Flags`,`VerifiedBuild`) VALUES
(38933,0,0,0);
INSERT INTO `areatrigger_create_properties` (`Id`,`IsCustom`,`AreaTriggerId`,`IsAreatriggerCustom`,`Flags`,`MoveCurveId`,`ScaleCurveId`,`MorphCurveId`,`FacingCurveId`,`AnimId`,`AnimKitId`,`DecalPropertiesId`,`SpellForVisuals`,`TimeToTargetScale`,`Shape`,`ShapeData0`,`ShapeData1`,`ShapeData2`,`ShapeData3`,`ShapeData4`,`ShapeData5`,`ShapeData6`,`ShapeData7`,`ScriptName`,`VerifiedBuild`) VALUES
(38933,0,38933,0,0,0,0,0,0,-1,0,0,NULL,0,0,6,6,0,0,0,0,0,0,'at_den_of_nalorakk_earthquake',0);

-- Volatile Totem 272074: rooted, Volatile Flames from its summon; level and health from Nanea's content tuning.
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_den_of_nalorakk_volatile_totem' WHERE `entry`=272074;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=3906 WHERE `Entry`=272074 AND `DifficultyID`=0;

-- Bonded Beasttamer 245145: Reposition 1266207 (jump beside a random player, then Shoot 1246847): first 0.0/26.6/41.3 s,
-- every 20.3/26.7/70.4 s (min/median/p90, mythic+ logs n 72 units / 83 casts).
DELETE FROM `smart_scripts` WHERE `entryorguid`=245145 AND `source_type`=0 AND `id`=2;
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`Difficulties`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`event_param5`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`target_type`,`target_param1`,`comment`) VALUES
(245145,0,2,0,'',0,0,100,0,20000,33000,22000,31000,0,11,1266207,0,0,5,0,'Bonded Beasttamer - In Combat - Cast ''Reposition'' (mythic+ logs n 83 casts/72 units; mdt,db2,wcl,wowhead)');
