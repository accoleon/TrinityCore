-- Starvation Effigy 245567 engages the players within 60 yd when summoned (Insatiable Hunger 1238801's own radius,
-- SpellRadius 48), not every player in the instance: a zone-wide engage puts members already released to the entrance
-- back in combat with an effigy across the dungeon, so a wiped party never leaves combat to regroup.
DELETE FROM `smart_scripts` WHERE `entryorguid`=245567 AND `source_type`=0 AND `id`=1;
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`Difficulties`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`event_param5`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`target_type`,`target_param1`,`target_param2`,`comment`) VALUES
(245567,0,1,0,'',54,0,100,0,0,0,0,0,0,123,0,0,0,17,0,60,'Starvation Effigy - Just Summoned - Add Threat 0 to players within 60 yd (Insatiable Hunger''s radius; it has InterruptFlags Combat: a cast begun before combat is cancelled when it engages)');
