-- Den of Nalorakk (map 2825): abilities of the dream-stretch trash. Timings: Warcraft Logs Mythic+ (the only logged
-- difficulty), used for every difficulty. Scripts: den_of_nalorakk.cpp.
-- Frostfang's passive Frostbite 1265402 (PROC_TRIGGER_SPELL -> 1265400; SpellAuraOptions ProcChance 20, ProcTypeMask 4 =
-- melee auto attack). SpellMgr::LoadSpellProcs generates its proc entry from the DB2 proc flags, so no `spell_proc` row.
-- Glacial Tomb 246591 (summoned on each encased player by 1241464's linked summon 1241468, SummonProperties 64: Faction 0,
-- no UseSummonerFaction) keeps its template faction when summoned (TempSummon::InitStats): 35 made it unattackable.
-- Glacial Tomb 1241463 (dummy), Cryo Surge 1239860 (periodic dummy), Snowdrift 1266178 (ground destination), Poison Spear
-- Volley 1246986 (dummy).
-- Areatriggers (sphere, ShapeData0/1 = radius); no DB2 AreaTrigger row exists for them, so the rows are ours (IsCustom 0,
-- the ids the DB2 spells name).
-- 40505 Snowdrift (1266178, the Glacial Revenant's death, 20 s): 5 yd, as the Sentinel of Winter's Snowdrift 37676.
-- 44242 Harsh Winter (1309947, on The Winter Squall): 10 yd, the value of Harsh Winter 1309951 effect 2 (dummy); a retail
-- video (youtu.be/gNJ-3-6k75A, 6:36) shows a cloud of about that size, and players stand inside it beside the Squall
-- to hit it. Units inside get 1309951 (INTERFERE_ENEMY_TARGETING / INTERFERE_ALL_TARGETING: no targeting into or out
-- of the cloud) and players also 1309964 (at_den_of_nalorakk_harsh_winter).

DELETE FROM `areatrigger_create_properties` WHERE `Id`=44242;
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `ShapeData0`, `ShapeData1`, `ScriptName`) VALUES
(44242, 0, 44242, 0, 10, 10, 'at_den_of_nalorakk_harsh_winter');

DELETE FROM `areatrigger_template` WHERE `Id` IN (40505, 44242);
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`) VALUES
(40505, 0),
(44242, 0);

UPDATE `creature_template` SET `faction`=16, `AIName`='SmartAI' WHERE `entry` IN (241872, 241911);
UPDATE `creature_template` SET `faction`=16, `ScriptName`='npc_den_of_nalorakk_glacial_tomb' WHERE `entry`=246591;
UPDATE `creature_template` SET `faction`=16, `AIName`='SmartAI', `CreatureImmunitiesId`=-172 WHERE `entry`=250478;

DELETE FROM `creature_template_addon` WHERE `entry`=241874;
INSERT INTO `creature_template_addon` (`entry`, `auras`) VALUES
(241874, '1265402');

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (241874, 250478);
DELETE FROM `smart_scripts` WHERE `entryorguid`=241876 AND `source_type`=0 AND `id`=1 AND `link`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(241874, 0, 0, 0, 4, 11, 1241226, 0, 1, 'Frostfang - On Aggro - Cast \'Bloodrush\' (mythic+ logs n 498 casts/496 units; mdt,db2,wcl,wowhead)'),
(241876, 0, 1, 0, 6, 11, 1266178, 2, 1, 'Glacial Revenant - On Death - Cast \'Snowdrift\' (triggered: the caster is dead) (mythic+ logs n 82 casts/82 units; mdt,db2,wcl,wowhead)'),
(250478, 0, 0, 0, 4, 11, 1309947, 0, 1, 'The Winter Squall - On Aggro - Cast \'Harsh Winter\' (mythic+ logs n 30 casts/30 units; mdt,db2,wcl,wowhead)');

DELETE FROM `spell_script_names` WHERE `spell_id` IN (1239860, 1239871, 1240280, 1241463, 1246986, 1247030, 1266178);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1239860, 'spell_den_of_nalorakk_cryo_surge_pick'),
(1239871, 'spell_den_of_nalorakk_cryo_surge_burst'),
(1241463, 'spell_den_of_nalorakk_glacial_tomb'),
(1240280, 'spell_den_of_nalorakk_pulverize'),
(1246986, 'spell_den_of_nalorakk_poison_spear_volley'),
(1247030, 'spell_den_of_nalorakk_poison_spear'),
(1266178, 'spell_den_of_nalorakk_snowdrift');
