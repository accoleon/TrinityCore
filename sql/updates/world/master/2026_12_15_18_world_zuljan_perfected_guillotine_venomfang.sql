-- Bite of Zul'jan: Perfected Guillotine 1306624 (the set bonus 1291726 version of Guillotine) chains to a second target and applies
-- Venomfang to both; Maze-roa's Venomfang 1291718 applies the Venomfang debuff 1306635, whose ticks and Venomfang Burst 1306639
-- read the wearer's 1291718 values.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_item_perfected_guillotine', 'spell_item_venomfang', 'spell_item_venomfang_debuff', 'spell_item_venomfang_burst');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1306624, 'spell_item_perfected_guillotine'),
(1291718, 'spell_item_venomfang'),
(1306635, 'spell_item_venomfang_debuff'),
(1306639, 'spell_item_venomfang_burst');
