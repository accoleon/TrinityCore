-- The Venomous Abyss bosses: the raid boss mechanic immunities (creature_immunities -173: charm, disorient, disarm, distract,
-- fear, grip, root, silence, sleep, snare, stun, freeze, knockout, polymorph, banish, shackle, turn, horror, daze, sap). A
-- Death Grip (mechanic grip) no longer pulls a boss that holds its ground, such as the Twin Fangs in the venom.
-- Sszorak
-- Vexhul
-- Ithraz
-- Zul'jan
-- Breath of Ula'tek
-- Blood of Ula'tek
-- Vashnik the Malignant
-- Gore-Rattle
-- Hex Lord Malacrass
-- First Mate Nama
-- Scrollsage Iku
-- Trader Gebbo
-- Ula'tek

UPDATE `creature_template` SET `faction`=16, `CreatureImmunitiesId`=-173, `ScriptName`='boss_sszorak' WHERE `entry`=257347;
UPDATE `creature_template` SET `faction`=16, `CreatureImmunitiesId`=-173, `ScriptName`='boss_coiled_altar' WHERE `entry` IN (257911, 259854);
UPDATE `creature_template` SET `faction`=16, `CreatureImmunitiesId`=-173, `ScriptName`='boss_entombed_sentinel' WHERE `entry` IN (258557, 258558);
UPDATE `creature_template` SET `faction`=16, `CreatureImmunitiesId`=-173, `ScriptName`='boss_vashnik_the_malignant' WHERE `entry`=259181;
UPDATE `creature_template` SET `faction`=16, `CreatureImmunitiesId`=-173, `ScriptName`='boss_gore_rattle' WHERE `entry`=259555;
UPDATE `creature_template` SET `faction`=16, `CreatureImmunitiesId`=-173, `ScriptName`='boss_lost_explorer' WHERE `entry` IN (261835, 261843, 261848);
UPDATE `creature_template` SET `KillCredit1`=257592, `faction`=16, `CreatureImmunitiesId`=-173, `ScriptName`='boss_ulatek' WHERE `entry`=268956;
