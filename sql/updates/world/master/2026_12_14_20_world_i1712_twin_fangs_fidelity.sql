-- The Twin Fangs (DungeonEncounter 3421): melee swing times, the scripts of Stone Breaker's no-player slam and Coiling Ichor's
-- Congealed Gore pool.

-- Vexhul and Ithraz swing at their tank every 2.75 s (the raid finder reference kills' melee intervals unslowed); a
-- BaseAttackTime of 0 left their melee without damage.
UPDATE `creature_template` SET `BaseAttackTime`=2750 WHERE `entry`=257361;
UPDATE `creature_template` SET `BaseAttackTime`=2750 WHERE `entry`=257368;

DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_ithraz_stone_breaker_shatter','spell_ithraz_coiling_ichor');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(1289153,'spell_ithraz_stone_breaker_shatter'),
(1290814,'spell_ithraz_coiling_ichor');
