-- The Twin Fangs (DungeonEncounter 3421): melee swing times, the scripts of Stone Breaker's no-player slam and Coiling Ichor's
-- Congealed Gore pool, the raid finder melee damage and the hatchlings behind the twins.

-- Vexhul and Ithraz swing at their tank every 2.75 s (the raid finder reference kills' melee intervals unslowed); a
-- BaseAttackTime of 0 left their melee without damage.
UPDATE `creature_template` SET `BaseAttackTime`=2750 WHERE `entry`=257361;
UPDATE `creature_template` SET `BaseAttackTime`=2750 WHERE `entry`=257368;

DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_ithraz_stone_breaker_shatter','spell_ithraz_coiling_ichor');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(1289153,'spell_ithraz_stone_breaker_shatter'),
(1290814,'spell_ithraz_coiling_ichor');

-- Raid finder melee: Clotted Bolt (50% weapon damage) hits a tank for a median 359 k in the raid finder reference kill
-- vNkXcCVTYx2p8BZD#1 and 10.9 k with a DamageModifier of 1 (melee: unmitigated 0.77-0.95 M per swing in 9YMvchz32nfwg7qX#6).
UPDATE `creature_template_difficulty` SET `DamageModifier`=33 WHERE `Entry` IN (257361,257368) AND `DifficultyID`=17;

-- The two Hatchlings of Vexhul spawned in the venom 9-13 yd behind the twins aggro on the melee at the twins in the first
-- seconds of every pull; no raid finder reference kill has a Hatchling of Vexhul among its enemies.
DELETE FROM `creature` WHERE `guid` IN (99401771,99401772) AND `id`=269071;
