-- Den of Nalorakk (map 2825): SmartAI drafts from tools/spawn-recon spec.json (timings: mythic+ logs).
-- Drafted: reviewed abilities (confirmed true) with n >= 5 casts, or edited. Adopt in a slice like any migration.
-- Starvation Effigy 245567 (SummonProperties 4873: Faction 0, no UseSummonerFaction) and Volatile Totem 272074 keep their
-- template faction 35 when summoned (TempSummon::InitStats), so Insatiable Hunger 1238801 / Volatile Flames 1309931
-- (UNIT_SRC_AREA_ENEMY) find no enemy and players cannot attack them. Magma Totem 248666 needs no change: SummonProperties
-- 5066 has UseSummonerFaction, so it takes the Ruthless Totemcaller's faction 16.
UPDATE `creature_template` SET `faction`=16 WHERE `entry` IN (245567,272074);
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (241809,241814,241816,245139,245143,245145,245146,245567,245752,245855,248666) AND `ScriptName`='';
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (241809,241814,241816,245139,245143,245145,245146,245567,245752,245855,248666) AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`Difficulties`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`event_param5`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`target_type`,`target_param1`,`comment`) VALUES
(241809,0,0,0,'',6,0,100,0,0,0,0,0,0,11,1238053,2,0,1,0,'Curious Yearling - On Death - Cast ''Mother''s Wrath'' (mythic+ logs n 480 casts/480 units; mdt,db2,wcl,wowhead)'),
(241814,0,0,0,'',0,0,100,0,0,3000,2500,9000,0,11,1241214,0,0,5,0,'Earthwhisper Tender - In Combat - Cast ''Earth Bolt'' (mythic+ logs n 1534 casts/203 units; mdt,db2,wcl,wowhead; edited)'),
(241814,0,1,0,'',0,0,100,0,0,19000,26500,35500,0,11,1297696,0,0,1,0,'Earthwhisper Tender - In Combat - Cast ''Healing Breeze'' (mythic+ logs n 476 casts/201 units; mdt,db2,wcl,wowhead)'),
(241816,0,0,0,'',0,0,100,0,0,9000,20000,23000,0,11,1238440,0,0,6,0,'Keen-Eyed Striker - In Combat - Cast ''Razor Dive'' (mythic+ logs n 625 casts/176 units; db2,wcl,wowhead)'),
(245139,0,0,0,'',0,0,100,0,0,6000,3000,14000,0,11,1246687,0,0,5,0,'Stormbound Mystic - In Combat - Cast ''Lightning Bolt'' (mythic+ logs n 699 casts/89 units; mdt,db2,wcl,wowhead)'),
(245139,0,1,0,'',0,0,100,0,0,23500,24000,29000,0,11,1297778,0,0,2,0,'Stormbound Mystic - In Combat - Cast ''Arc Lightning'' (mythic+ logs n 264 casts/89 units; mdt,db2,wcl,wowhead; edited)'),
(245143,0,0,0,'',0,0,100,0,0,9000,15000,16000,0,11,1246820,0,0,1,0,'Ruthless Totemcaller - In Combat - Cast ''Magma Totem'' (mythic+ logs n 372 casts/94 units; mdt,db2,wcl,wowhead)'),
(245145,0,0,0,'',0,0,100,0,0,0,2000,3500,0,11,1246847,0,0,2,0,'Bonded Beasttamer - In Combat - Cast ''Shoot'' (mythic+ logs n 3505 casts/100 units; mdt,db2,wcl,wowhead)'),
(245145,0,1,0,'',0,0,100,0,0,30000,24000,27500,0,11,1246860,0,0,1,0,'Bonded Beasttamer - In Combat - Cast ''Bestial Wrath'' (mythic+ logs n 386 casts/100 units; db2,wcl,wowhead)'),
(245146,0,0,0,'',0,0,100,0,0,9000,23000,23500,0,11,1246957,0,0,1,0,'Grizzled Warbringer - In Combat - Cast ''Primal Echo'' (mythic+ logs n 288 casts/90 units; mdt,littlewigs,db2,wcl)'),
(245146,0,1,0,'',0,0,100,0,6000,14500,18000,23500,0,11,1246986,0,0,1,0,'Grizzled Warbringer - In Combat - Cast ''Poison Spear Volley'' (mythic+ logs n 261 casts/77 units; mdt,db2,wcl)'),
(245567,0,0,0,'',0,0,100,0,0,0,6000,6500,0,11,1238801,0,0,1,0,'Starvation Effigy - In Combat - Cast ''Insatiable Hunger'' (mythic+ logs n 204 casts/117 units; mdt,littlewigs,dbm,db2,wcl,wowhead)'),
(245567,0,1,0,'',54,0,100,0,0,0,0,0,0,38,0,0,0,1,0,'Starvation Effigy - Just Summoned - Set In Combat With Zone (Insatiable Hunger has InterruptFlags Combat: a cast begun before combat is cancelled when it engages)'),
(245752,0,0,0,'',0,0,100,0,0,9000,20000,23000,0,11,1238440,0,0,6,0,'Keen-Eyed Striker - In Combat - Cast ''Razor Dive'' (mythic+ logs n 6 casts/2 units; db2,wcl,wowhead; edited)'),
(245752,0,1,0,'',4,0,100,0,0,0,0,0,0,11,1239394,0,0,1,0,'Keen-Eyed Striker - On Aggro - Cast ''Scavenge'' (mythic+ logs n 29 casts/29 units; mdt,db2,wcl,wowhead)'),
(245855,0,0,0,'',0,0,100,0,4000,7000,25500,27500,0,11,1238687,0,0,1,0,'Spirit of Hunger - In Combat - Cast ''Feast of Misery'' (mythic+ logs n 108 casts/48 units; mdt,littlewigs,dbm,db2,wcl,wowhead)'),
(245855,0,1,0,'',0,0,100,0,500,3500,23500,26500,0,11,1238760,0,0,1,0,'Spirit of Hunger - In Combat - Cast ''Starvation Effigy'' (mythic+ logs n 127 casts/48 units; mdt,db2,wcl,wowhead)'),
(248666,0,0,0,'',4,0,100,0,0,0,0,0,0,11,1246821,0,0,1,0,'Magma Totem - On Aggro - Cast ''Searing Magma'' (mythic+ logs n 372 casts/341 units; db2,wcl,wowhead)');

-- Mother's Wrath 1238053 (effects 0-2, UNIT_DEST_AREA_ENTRY) and Bestial Wrath 1246860 (effect 1) pick their area targets by creature entry.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry` IN (1238053,1246860);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`ConditionStringValue1`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(13,7,1238053,0,0,31,0,3,241808,0,'',0,0,0,'','Mother''s Wrath - implicit target - Territorial Matriarch'),
(13,2,1246860,0,0,31,0,3,245190,0,'',0,0,0,'','Bestial Wrath effect 1 - implicit target - Loyal Saberfang');
