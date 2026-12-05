-- Cindershard Coal (gameobject 377012, quest 66056 'Forging A New Future'): a use of the coal may wake an
-- Animated Cindershard (189875) beside the player, which attacks the player and drops the coal (192548).
-- The use is the chest's open (Spell::EffectOpenLock -> GameObject::Use -> OnGossipHello); filter 1 skips
-- the report-use packet that follows it, so one open rolls the chance once.
UPDATE `gameobject_template` SET `AIName`='SmartGameObjectAI' WHERE `entry`=377012;
DELETE FROM `smart_scripts` WHERE `entryorguid`=377012 AND `source_type`=1;
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`Difficulties`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`event_param5`,`event_param_string`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`action_param4`,`action_param5`,`action_param6`,`action_param7`,`action_param_string`,`target_type`,`target_param1`,`target_param2`,`target_param3`,`target_param4`,`target_param_string`,`target_x`,`target_y`,`target_z`,`target_o`,`comment`) VALUES
(377012,1,0,0,'',64,0,30,0,1,0,0,0,0,'',12,189875,2,120000,0,4,0,0,NULL,7,0,0,0,0,NULL,2,2,0,0,'Cindershard Coal - On Use - Summon Creature ''Animated Cindershard'' (attacks the invoker)');

-- Animated Cindershard: hostile, and its loot carries the coal while the objective is open.
UPDATE `creature_template` SET `faction`=14 WHERE `entry`=189875;
UPDATE `creature_template_difficulty` SET `LootID`=189875 WHERE `Entry`=189875;
DELETE FROM `creature_loot_template` WHERE `Entry`=189875 AND `Item`=192548;
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES
(189875,0,192548,100,1,1,0,1,1,'Cindershard Coal');
