-- Combustion 190319: Slow Burn 383967 (mastery from critical strike rating) replaces the Improved Combustion binding;
-- Flame Accelerant 453282 is a passive cast-time modifier in DB2 and carries no script.

DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((190319, 'spell_mage_improved_combustion'), (190319, 'spell_mage_slow_burn'), (453282, 'spell_mage_flame_accelerant'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(190319, 'spell_mage_slow_burn');
