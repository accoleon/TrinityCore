-- Den of Nalorakk (map 2825): Warding Incense 257419 (spawns 11000454, 11000612). Its spellclick is Burn Incense 1271538
-- (4 s cast at the incense; Warcraft Logs Rq8vjW6TXLaMwYPA#1: begincast at the incense, then the burner applies Warding
-- Incense 1271545 to all five players), usable by a Druid in Bear Form or a player with 25 Midnight Alchemy (PlayerCondition
-- 149611's failure text; its own logic negates both slots, so the condition is written out: aura 5487 or skill 2906 >= 25).
-- spell_den_of_nalorakk_burn_incense gives the buff and spends the incense.
UPDATE `creature_template` SET `npcflag`=`npcflag`|16777216 WHERE `entry`=257419;

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry`=257419;
INSERT INTO `npc_spellclick_spells` (`npc_entry`,`spell_id`,`cast_flags`,`user_type`) VALUES
(257419,1271538,1,0);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup`=257419 AND `SourceEntry`=1271538;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry`=1271545;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(18,257419,1271538,0,0,1,0,5487,0,0,0,0,0,'','Warding Incense - Burn Incense: a Druid in Bear Form'),
(18,257419,1271538,0,1,7,0,2906,25,0,0,0,0,'','Warding Incense - Burn Incense: or 25 Midnight Alchemy'),
(13,1,1271545,0,0,32,0,16,0,0,0,0,0,'','Warding Incense - players only');

DELETE FROM `spell_script_names` WHERE `spell_id`=1271538;
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(1271538,'spell_den_of_nalorakk_burn_incense');
