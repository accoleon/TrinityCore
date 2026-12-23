-- Demonology: Summon Demonic Tyrant summons the variant Antoran Armaments picks, the armored Demonic Tyrant's auto attack is
-- Burning Cleave, and Fel Firebolt carries Infernal Rapidity

UPDATE `creature_template` SET `faction`=35, `ScriptName`='npc_warl_demonic_tyrant' WHERE `entry`=250289;

DELETE FROM `spell_script_names` WHERE `spell_id` IN (104318, 265187);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(104318, 'spell_warl_fel_firebolt'),
(265187, 'spell_warl_summon_demonic_tyrant');
