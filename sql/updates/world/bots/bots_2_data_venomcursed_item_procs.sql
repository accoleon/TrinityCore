-- Venomcursed equip procs carry the equip aura's scaled amounts and ignore passive casts

DELETE FROM `spell_script_names` WHERE `spell_id` IN (1307906, 1307923, 1307928, 1317036, 1317582);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1307906, 'spell_item_venomcursed_single_stat'),
(1307923, 'spell_item_venomcursed_single_stat'),
(1307928, 'spell_item_venomcursed_single_stat'),
(1317036, 'spell_item_venomcursed_single_stat'),
(1317582, 'spell_item_venomcursed_ascendance');
