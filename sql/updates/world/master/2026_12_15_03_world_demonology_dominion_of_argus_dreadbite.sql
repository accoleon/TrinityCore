-- Demonology: the Dominion of Argus demons cast their spells, the Antoran Jailer's Soul Barrage strikes, Dreadbite reads its owner's
-- spell power and strikes all targets only with Dreadlash
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_warl_soul_barrage', 'spell_warl_dreadbite');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1292384, 'spell_warl_soul_barrage'),
(271971, 'spell_warl_dreadbite');

UPDATE `creature_template` SET `AIName` = '', `ScriptName` = 'npc_warl_antoran_jailer' WHERE `entry` = 255147;
UPDATE `creature_template` SET `AIName` = '', `ScriptName` = 'npc_warl_antoran_inquisitor' WHERE `entry` = 258242;
UPDATE `creature_template` SET `AIName` = '', `ScriptName` = 'npc_warl_lady_sacrolash' WHERE `entry` = 260076;
UPDATE `creature_template` SET `AIName` = '', `ScriptName` = 'npc_warl_grand_warlock_alythess' WHERE `entry` = 260077;
