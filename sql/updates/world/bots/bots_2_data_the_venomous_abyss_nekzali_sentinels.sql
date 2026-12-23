-- The Venomous Abyss: Nek'zali the Soulcoiler (DungeonEncounter 3470) and the Entombed Sentinels (3445) run their own
-- boss scripts; the adds they summon are hostile and scripted.

UPDATE `creature_template` SET `faction`=16, `ScriptName`='boss_nekzali_the_soulcoiler' WHERE `entry`=259927;
UPDATE `creature_template` SET `faction`=16, `ScriptName`='npc_venomous_abyss_venom_coagulation' WHERE `entry`=260766;
UPDATE `creature_template` SET `faction`=16, `ScriptName`='npc_venomous_abyss_restless_amani' WHERE `entry`=261509;
UPDATE `creature_template` SET `faction`=16, `ScriptName`='npc_venomous_abyss_echo_of_jawae' WHERE `entry`=263050;

DELETE FROM `spell_script_names` WHERE `spell_id` IN (1284103, 1284110, 1284251, 1284483, 1284487, 1285681, 1287426, 1288232, 1288260, 1289855, 1290003, 1292036, 1299673);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1284103, 'spell_nekzali_possession_barrage_aura'),
(1284110, 'spell_nekzali_hollowing_strikes'),
(1284251, 'spell_sentinels_venom_coagulation'),
(1284483, 'spell_sentinels_blighted_blood'),
(1284487, 'spell_sentinels_bloodvenom_injection'),
(1285681, 'spell_nekzali_soulcoil_ignition'),
(1287426, 'spell_nekzali_essence_rend'),
(1288232, 'spell_sentinels_unstable_miasma'),
(1288260, 'spell_sentinels_unstable_miasma_debuff'),
(1289855, 'spell_nekzali_hungering_pyre'),
(1290003, 'spell_nekzali_uncoiling'),
(1292036, 'spell_nekzali_possession_barrage'),
(1299673, 'spell_nekzali_invoke');
