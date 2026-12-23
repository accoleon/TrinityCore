-- Gebbo's Bottomless Bag 1292291 and the artifacts whose amounts change while they last.

DELETE FROM `spell_script_names` WHERE `spell_id` IN (1292291, 1292299, 1292300, 1306870);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1292291, 'spell_item_gebbos_bottomless_bag'),
(1292299, 'spell_item_gebbos_bottomless_bag_drift'),
(1292300, 'spell_item_gebbos_bottomless_bag_totem'),
(1306870, 'spell_item_gebbos_bottomless_bag_drift');
