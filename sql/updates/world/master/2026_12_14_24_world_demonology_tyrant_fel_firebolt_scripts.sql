-- Demonology: Summon Demonic Tyrant summons the variant Antoran Armaments picks, the armored Demonic Tyrant's auto attack is
-- Burning Cleave, and Fel Firebolt carries Infernal Rapidity
DELETE FROM `spell_script_names` WHERE `spell_id` IN (265187, 1264093, 104318) AND `ScriptName` IN ('spell_warl_summon_demonic_tyrant', 'spell_warl_burning_cleave', 'spell_warl_fel_firebolt');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(265187, 'spell_warl_summon_demonic_tyrant'),
(1264093, 'spell_warl_burning_cleave'),
(104318, 'spell_warl_fel_firebolt');

UPDATE `creature_template` SET `ScriptName` = 'npc_warl_demonic_tyrant' WHERE `entry` = 250289;
