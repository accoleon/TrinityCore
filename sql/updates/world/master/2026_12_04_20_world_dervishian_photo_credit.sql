-- A Thousand Words (66529), The Waking Shores: "Photograph Dervishian near the Proto-Dragon Skeleton". The objective is
-- the credit creature 193927 "Picture with Dervishian Q6 Credit [DNT]"; nothing credits it, and the quest's only ender
-- 189484 has no spawn. Dervishian 193954 stands next to the dragon skull (spawn 99031834) once she has walked there:
--   smart_scripts -> Catalog 372815 on that spawn gives 193927's kill credit to the caster. A per-spawn script replaces
--                    the entry's script, so the spawn also carries the entry's gossip credit row; the camp spawn
--                    99029111 keeps the entry script and credits nothing;
--   conditions    -> Catalog's cone also accepts Dervishian;
--   questender    -> Dervishian turns the quest in (189484 stays).

DELETE FROM `smart_scripts` WHERE `entryorguid`=-99031834 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`Difficulties`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`event_param5`,`event_param_string`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`action_param4`,`action_param5`,`action_param6`,`action_param7`,`action_param_string`,`target_type`,`target_param1`,`target_param2`,`target_param3`,`target_param4`,`target_param_string`,`target_x`,`target_y`,`target_z`,`target_o`,`comment`) VALUES
(-99031834,0,100,0,'',64,0,100,0,0,0,0,0,0,'',33,193954,0,0,0,0,0,0,NULL,7,0,0,0,0,NULL,0,0,0,0,'On player opened gossip - Gossip player: Give kill credit Kill Credit - Oathstone Chat (190899)'),
(-99031834,0,101,0,'',8,0,100,0,372815,0,0,0,0,'',33,193927,0,0,0,0,0,0,NULL,7,0,0,0,0,NULL,0,0,0,0,'Dervishian at the Proto-Dragon Skeleton - On Spellhit Catalog - Quest Credit Picture with Dervishian Q6 Credit [DNT] to Invoker');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry`=372815 AND `ConditionTypeOrReference`=31 AND `ConditionValue2`=193954;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`ConditionStringValue1`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(13,1,372815,0,6,31,0,3,193954,0,'',0,0,0,'','Catalog - target Dervishian');

DELETE FROM `creature_questender` WHERE `quest`=66529 AND `id`=193954;
INSERT INTO `creature_questender` (`id`,`quest`,`VerifiedBuild`) VALUES (193954,66529,0);
