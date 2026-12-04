-- Wulferd's Award-Winning Camera (66524), The Waking Shores: photograph a Proto-Dragon Egg, an Optimistic Whelp and a
-- Hungry Proto-Drake.
--
-- The camera 192465 casts 372822, which triggers 372817: an OVERRIDE_SPELLS aura with OverrideSpellData 2144, whose one
-- spell is Catalog 372815 (DUMMY, TARGET_UNIT_CONE_CASTER_TO_DEST_ENTRY, 30 degrees, 70 yd). The objectives are the
-- credit creatures 189775 "Camera Credit Egg [DNT]", 193743 "Camera Credit Whelp [DNT]" and 193745 "Camera Credit
-- Juvenile [DNT]"; nothing in this tree, the LoreWalker TDB or the DB2 spell effects credits them, and Catalog has no
-- target conditions. All rows below are inferred from the spell data and the quest text:
--   conditions    -> Catalog's cone accepts only Proto-Dragon Egg 193793, Optimistic Whelp 191284 and Hungry
--                    Proto-Drake 192716;
--   smart_scripts -> each of those, hit by Catalog, gives its credit creature's kill credit to the caster;
--   creature      -> one Hungry Proto-Drake 192716 (the friendly, unspawned template) over the water at the guide's
--                    "Photograph a Hungry Proto-Drake Catching a Fish" point; the drake 191703 nearby is hostile and
--                    170 yd away.
-- The timing of the retail photographs (the whelp after it jumps to take off, the drake after it grabs the fish) is
-- not modelled: the creature in the cone is enough.

UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (193793,191284,192716);

DELETE FROM `smart_scripts` WHERE `entryorguid` IN (193793,191284,192716) AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`Difficulties`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`event_param5`,`event_param_string`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`action_param4`,`action_param5`,`action_param6`,`action_param7`,`action_param_string`,`target_type`,`target_param1`,`target_param2`,`target_param3`,`target_param4`,`target_param_string`,`target_x`,`target_y`,`target_z`,`target_o`,`comment`) VALUES
(193793,0,0,0,'',8,0,100,0,372815,0,0,0,0,'',33,189775,0,0,0,0,0,0,NULL,7,0,0,0,0,NULL,0,0,0,0,'Proto-Dragon Egg - On Spellhit Catalog - Quest Credit Camera Credit Egg [DNT] to Invoker'),
(191284,0,0,0,'',8,0,100,0,372815,0,0,0,0,'',33,193743,0,0,0,0,0,0,NULL,7,0,0,0,0,NULL,0,0,0,0,'Optimistic Whelp - On Spellhit Catalog - Quest Credit Camera Credit Whelp [DNT] to Invoker'),
(192716,0,0,0,'',8,0,100,0,372815,0,0,0,0,'',33,193745,0,0,0,0,0,0,NULL,7,0,0,0,0,NULL,0,0,0,0,'Hungry Proto-Drake - On Spellhit Catalog - Quest Credit Camera Credit Juvenile [DNT] to Invoker');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry`=372815;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`ConditionStringValue1`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(13,1,372815,0,0,31,0,3,193793,0,'',0,0,0,'','Catalog - target Proto-Dragon Egg'),
(13,1,372815,0,1,31,0,3,191284,0,'',0,0,0,'','Catalog - target Optimistic Whelp'),
(13,1,372815,0,2,31,0,3,192716,0,'',0,0,0,'','Catalog - target Hungry Proto-Drake');

DELETE FROM `creature` WHERE `guid`=99466522;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(99466522,192716,2444,13644,13733,'0',0,0,0,-1,0,0,1186.48,1153.28,27.5,2.0,120,0,0,NULL,0,NULL,NULL,NULL,NULL,'',NULL,0);
