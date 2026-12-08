-- Echoes of the Fallen: Brena's Totem pulses Contact Spirit on the tuskarr corpses within 10 yd; each corpse
-- it reaches makes the totem's summoner summon that corpse's spirit, and the spirit credits its summoner once
-- (the per-spirit hidden objective guards the shared count).

-- The two cave-mouth corpses carry each other's entry (wowhead and the guide place Popoak at the first, Lutokk at the second)
UPDATE `creature` SET `id`=186197 WHERE `guid`=99030424 AND `id` IN (186197,188853);
UPDATE `creature` SET `id`=188853 WHERE `guid`=99030425 AND `id` IN (186197,188853);

-- The corpse look moves from the entry to the corpse spawns, so a summoned spirit stands
UPDATE `creature_template_addon` SET `VisFlags`=0, `auras`='' WHERE `entry` IN (188853,188854,188855,188856);
DELETE FROM `creature_addon` WHERE `guid` IN (9001114,9001115,9001116,9001117,99030424,99030425,99030426);
INSERT INTO `creature_addon` (`guid`,`PathId`,`mount`,`MountCreatureID`,`StandState`,`AnimTier`,`VisFlags`,`SheathState`,`PvPFlags`,`emote`,`aiAnimKit`,`movementAnimKit`,`meleeAnimKit`,`visibilityDistanceType`,`auras`) VALUES
(9001114,0,0,0,0,0,4,1,0,0,0,0,0,0,'130966'),
(9001115,0,0,0,0,0,4,1,0,0,0,0,0,0,'130966'),
(9001116,0,0,0,0,0,4,1,0,0,0,0,0,0,'130966'),
(9001117,0,0,0,0,0,4,1,0,0,0,0,0,0,'130966'),
(99030424,0,0,0,0,0,4,1,0,0,0,0,0,0,'130966'),
(99030425,0,0,0,0,0,4,1,0,0,0,0,0,0,'130966'),
(99030426,0,0,0,0,0,4,1,0,0,0,0,0,0,'130966');

UPDATE `creature_template` SET `AIName`='SmartAI', `ScriptName`='' WHERE `entry` IN (188820,186197,188853,188854,188855,188856);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (188820,186197,188853,188854,188855,188856);
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`Difficulties`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`event_param5`,`event_param_string`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`action_param4`,`action_param5`,`action_param6`,`action_param7`,`action_param_string`,`target_type`,`target_param1`,`target_param2`,`target_param3`,`target_param4`,`target_param_string`,`target_x`,`target_y`,`target_z`,`target_o`,`comment`) VALUES
(188820,0,0,0,'',60,0,100,0,0,0,5000,5000,0,'',11,371592,2,0,0,0,0,0,NULL,1,0,0,0,0,NULL,0,0,0,0,'Brena''s Totem - Update - Cast Contact Spirit'),
(188820,0,1,0,'',31,0,100,0,371592,0,15000,15000,0,'',86,371673,2,23,0,0,0,0,NULL,7,0,0,0,0,NULL,0,0,0,0,'Brena''s Totem - On Contact Spirit hit Popoak - Summoner casts Summon Tuskarr 1'),
(188820,0,2,0,'',31,0,100,0,371592,0,15000,15000,0,'',86,371743,2,23,0,0,0,0,NULL,7,0,0,0,0,NULL,0,0,0,0,'Brena''s Totem - On Contact Spirit hit Lutokk - Summoner casts Summon Tuskarr 2'),
(188820,0,3,0,'',31,0,100,0,371592,0,15000,15000,0,'',86,371744,2,23,0,0,0,0,NULL,7,0,0,0,0,NULL,0,0,0,0,'Brena''s Totem - On Contact Spirit hit Kaqiata - Summoner casts Summon Tuskarr 3'),
(188820,0,4,0,'',31,0,100,0,371592,0,15000,15000,0,'',86,371745,2,23,0,0,0,0,NULL,7,0,0,0,0,NULL,0,0,0,0,'Brena''s Totem - On Contact Spirit hit Tuyuki - Summoner casts Summon Tuskarr 4'),
(188820,0,5,0,'',31,0,100,0,371592,0,15000,15000,0,'',86,371746,2,23,0,0,0,0,NULL,7,0,0,0,0,NULL,0,0,0,0,'Brena''s Totem - On Contact Spirit hit Nomurok - Summoner casts Summon Tuskarr 5'),
(186197,0,0,1,'',54,0,100,0,0,0,0,0,0,'',33,186237,0,0,0,0,0,0,NULL,7,0,0,0,0,NULL,0,0,0,0,'Popoak - Just summoned - Summoner: kill credit Totem Charged'),
(186197,0,1,0,'',61,0,100,0,0,0,0,0,0,'',33,186197,0,0,0,0,0,0,NULL,7,0,0,0,0,NULL,0,0,0,0,'Popoak - Linked - Summoner: kill credit Popoak'),
(188853,0,0,1,'',54,0,100,0,0,0,0,0,0,'',33,186237,0,0,0,0,0,0,NULL,7,0,0,0,0,NULL,0,0,0,0,'Lutokk - Just summoned - Summoner: kill credit Totem Charged'),
(188853,0,1,0,'',61,0,100,0,0,0,0,0,0,'',33,188853,0,0,0,0,0,0,NULL,7,0,0,0,0,NULL,0,0,0,0,'Lutokk - Linked - Summoner: kill credit Lutokk'),
(188854,0,0,1,'',54,0,100,0,0,0,0,0,0,'',33,186237,0,0,0,0,0,0,NULL,7,0,0,0,0,NULL,0,0,0,0,'Kaqiata - Just summoned - Summoner: kill credit Totem Charged'),
(188854,0,1,0,'',61,0,100,0,0,0,0,0,0,'',33,188854,0,0,0,0,0,0,NULL,7,0,0,0,0,NULL,0,0,0,0,'Kaqiata - Linked - Summoner: kill credit Kaqiata'),
(188855,0,0,1,'',54,0,100,0,0,0,0,0,0,'',33,186237,0,0,0,0,0,0,NULL,7,0,0,0,0,NULL,0,0,0,0,'Tuyuki - Just summoned - Summoner: kill credit Totem Charged'),
(188855,0,1,0,'',61,0,100,0,0,0,0,0,0,'',33,188855,0,0,0,0,0,0,NULL,7,0,0,0,0,NULL,0,0,0,0,'Tuyuki - Linked - Summoner: kill credit Tuyuki'),
(188856,0,0,1,'',54,0,100,0,0,0,0,0,0,'',33,186237,0,0,0,0,0,0,NULL,7,0,0,0,0,NULL,0,0,0,0,'Nomurok - Just summoned - Summoner: kill credit Totem Charged'),
(188856,0,1,0,'',61,0,100,0,0,0,0,0,0,'',33,188856,0,0,0,0,0,0,NULL,7,0,0,0,0,NULL,0,0,0,0,'Nomurok - Linked - Summoner: kill credit Nomurok');

-- Contact Spirit and the five Summon Tuskarr spells reach only a corpse (the feign-death aura) of their own entry;
-- a totem hit summons only that corpse's spirit; a spirit credits only a summoner whose own spirit objective is still 0
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry` IN (371592,371673,371743,371744,371745,371746);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceEntry` IN (188820,186197,188853,188854,188855,188856) AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`ConditionStringValue1`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(13,1,371592,0,0,31,0,3,186197,0,'',0,0,0,'','Contact Spirit - Popoak'),
(13,1,371592,0,0,1,0,130966,0,0,'',0,0,0,'','Contact Spirit - Popoak corpse'),
(13,1,371592,0,1,31,0,3,188853,0,'',0,0,0,'','Contact Spirit - Lutokk'),
(13,1,371592,0,1,1,0,130966,0,0,'',0,0,0,'','Contact Spirit - Lutokk corpse'),
(13,1,371592,0,2,31,0,3,188854,0,'',0,0,0,'','Contact Spirit - Kaqiata'),
(13,1,371592,0,2,1,0,130966,0,0,'',0,0,0,'','Contact Spirit - Kaqiata corpse'),
(13,1,371592,0,3,31,0,3,188855,0,'',0,0,0,'','Contact Spirit - Tuyuki'),
(13,1,371592,0,3,1,0,130966,0,0,'',0,0,0,'','Contact Spirit - Tuyuki corpse'),
(13,1,371592,0,4,31,0,3,188856,0,'',0,0,0,'','Contact Spirit - Nomurok'),
(13,1,371592,0,4,1,0,130966,0,0,'',0,0,0,'','Contact Spirit - Nomurok corpse'),
(13,1,371673,0,0,31,0,3,186197,0,'',0,0,0,'','Summon Tuskarr 1 - at Popoak'),
(13,1,371673,0,0,1,0,130966,0,0,'',0,0,0,'','Summon Tuskarr 1 - at a corpse'),
(13,1,371743,0,0,31,0,3,188853,0,'',0,0,0,'','Summon Tuskarr 2 - at Lutokk'),
(13,1,371743,0,0,1,0,130966,0,0,'',0,0,0,'','Summon Tuskarr 2 - at a corpse'),
(13,1,371744,0,0,31,0,3,188854,0,'',0,0,0,'','Summon Tuskarr 3 - at Kaqiata'),
(13,1,371744,0,0,1,0,130966,0,0,'',0,0,0,'','Summon Tuskarr 3 - at a corpse'),
(13,1,371745,0,0,31,0,3,188855,0,'',0,0,0,'','Summon Tuskarr 4 - at Tuyuki'),
(13,1,371745,0,0,1,0,130966,0,0,'',0,0,0,'','Summon Tuskarr 4 - at a corpse'),
(13,1,371746,0,0,31,0,3,188856,0,'',0,0,0,'','Summon Tuskarr 5 - at Nomurok'),
(13,1,371746,0,0,1,0,130966,0,0,'',0,0,0,'','Summon Tuskarr 5 - at a corpse'),
(22,2,188820,0,0,31,0,3,186197,0,'',0,0,0,'','Brena''s Totem - hit Popoak'),
(22,3,188820,0,0,31,0,3,188853,0,'',0,0,0,'','Brena''s Totem - hit Lutokk'),
(22,4,188820,0,0,31,0,3,188854,0,'',0,0,0,'','Brena''s Totem - hit Kaqiata'),
(22,5,188820,0,0,31,0,3,188855,0,'',0,0,0,'','Brena''s Totem - hit Tuyuki'),
(22,6,188820,0,0,31,0,3,188856,0,'',0,0,0,'','Brena''s Totem - hit Nomurok'),
(22,1,186197,0,0,48,0,427023,0,0,'',0,0,0,'','Popoak - summoner has not contacted Popoak'),
(22,1,188853,0,0,48,0,427045,0,0,'',0,0,0,'','Lutokk - summoner has not contacted Lutokk'),
(22,1,188854,0,0,48,0,427046,0,0,'',0,0,0,'','Kaqiata - summoner has not contacted Kaqiata'),
(22,1,188855,0,0,48,0,427047,0,0,'',0,0,0,'','Tuyuki - summoner has not contacted Tuyuki'),
(22,1,188856,0,0,48,0,427048,0,0,'',0,0,0,'','Nomurok - summoner has not contacted Nomurok');
