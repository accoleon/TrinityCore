-- The Venomous Abyss: Sszorak (DungeonEncounter 3420) and The Twin Fangs (3421) run their own boss scripts. Ithraz and
-- Vexhul share one script, which reads the creature entry; the Spawn of Vexhul that Venomous Emergence calls is hostile.
UPDATE `creature_template` SET `ScriptName`='boss_sszorak' WHERE `entry`=257347;
UPDATE `creature_template` SET `ScriptName`='boss_twin_fangs' WHERE `entry` IN (257361,257368);
UPDATE `creature_template` SET `ScriptName`='npc_twin_fangs_spawn_of_vexhul', `faction`=16 WHERE `entry`=264023;

DELETE FROM `spell_script_names` WHERE `spell_id` IN (1277051,1285425,1285453,1305963,1289192,1289237,1289994,1290336,1288538,1290654)
    AND `ScriptName` IN ('spell_sszorak_mutilated_gash','spell_sszorak_raging_crosswinds','spell_sszorak_venomous_surge',
    'spell_vexhul_caustic_deluge','spell_vexhul_caustic_deluge_tick','spell_vexhul_caustic_deluge_splash',
    'spell_twin_fangs_eternal_venom','spell_ithraz_stone_breaker','spell_ithraz_ravenous_feast_strike');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(1277051,'spell_sszorak_mutilated_gash'),
(1285425,'spell_sszorak_raging_crosswinds'),
(1285453,'spell_sszorak_raging_crosswinds'),
(1305963,'spell_sszorak_venomous_surge'),
(1289192,'spell_vexhul_caustic_deluge'),
(1289237,'spell_vexhul_caustic_deluge_tick'),
(1289994,'spell_vexhul_caustic_deluge_splash'),
(1290336,'spell_twin_fangs_eternal_venom'),
(1288538,'spell_ithraz_stone_breaker'),
(1290654,'spell_ithraz_ravenous_feast_strike');
