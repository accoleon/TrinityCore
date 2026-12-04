-- The Venomous Abyss: Nek'zali the Soulcoiler (DungeonEncounter 3470) and the Entombed Sentinels (3445) run their own
-- boss scripts; the adds they summon are hostile and scripted.
UPDATE `creature_template` SET `ScriptName`='boss_nekzali_the_soulcoiler' WHERE `entry`=259927;
UPDATE `creature_template` SET `ScriptName`='boss_entombed_sentinel' WHERE `entry` IN (258557,258558);
UPDATE `creature_template` SET `ScriptName`='npc_venomous_abyss_restless_amani', `faction`=16 WHERE `entry`=261509;
UPDATE `creature_template` SET `ScriptName`='npc_venomous_abyss_echo_of_jawae', `faction`=16 WHERE `entry`=263050;
UPDATE `creature_template` SET `ScriptName`='npc_venomous_abyss_venom_coagulation', `faction`=16 WHERE `entry`=260766;

DELETE FROM `spell_script_names` WHERE `spell_id` IN (1285681,1290003,1287426,1287427,1292036,1284103,1292034,1284110,1299673,1289855,1284251,1284483,1288232,1284487,1288260);
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(1285681,'spell_nekzali_soulcoil_ignition'),
(1290003,'spell_nekzali_uncoiling'),
(1287426,'spell_nekzali_essence_rend'),
(1287427,'spell_nekzali_essence_rend_line'),
(1292036,'spell_nekzali_possession_barrage'),
(1284103,'spell_nekzali_possession_barrage_aura'),
(1292034,'spell_nekzali_possession_barrage_bolt'),
(1284110,'spell_nekzali_hollowing_strikes'),
(1299673,'spell_nekzali_invoke'),
(1289855,'spell_nekzali_hungering_pyre'),
(1284251,'spell_sentinels_venom_coagulation'),
(1284483,'spell_sentinels_blighted_blood'),
(1288232,'spell_sentinels_unstable_miasma'),
(1284487,'spell_sentinels_bloodvenom_injection'),
(1288260,'spell_sentinels_unstable_miasma_debuff');
