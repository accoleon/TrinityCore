-- Gebbo's Bottomless Bag 1292291 and the artifacts whose amounts change while they last.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_item_gebbos_bottomless_bag', 'spell_item_gebbos_bottomless_bag_drift', 'spell_item_gebbos_bottomless_bag_totem');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1292291, 'spell_item_gebbos_bottomless_bag'),
(1292299, 'spell_item_gebbos_bottomless_bag_drift'),
(1306870, 'spell_item_gebbos_bottomless_bag_drift'),
(1292300, 'spell_item_gebbos_bottomless_bag_totem');
