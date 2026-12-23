-- Demonology: the Dominion of Argus demons cast their spells, the Antoran Jailer's Soul Barrage strikes, Dreadbite adds weapon damage,
-- reads its owner's spell power and strikes all targets only with Dreadlash, Eye Explosion deals its damage once per Diabolic Oculus

UPDATE `creature_template` SET `faction`=35, `ScriptName`='npc_warl_antoran_jailer' WHERE `entry`=255147;
UPDATE `creature_template` SET `faction`=35, `ScriptName`='npc_warl_antoran_inquisitor' WHERE `entry`=258242;
UPDATE `creature_template` SET `faction`=35, `ScriptName`='npc_warl_lady_sacrolash' WHERE `entry`=260076;
UPDATE `creature_template` SET `faction`=35, `ScriptName`='npc_warl_grand_warlock_alythess' WHERE `entry`=260077;

DELETE FROM `spell_script_names` WHERE `spell_id` IN (271971, 1269800, 1292384);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(271971, 'spell_warl_dreadbite'),
(1269800, 'spell_warl_eye_explosion'),
(1292384, 'spell_warl_soul_barrage');
