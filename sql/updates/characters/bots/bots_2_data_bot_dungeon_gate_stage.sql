-- What a dungeon gate's uses do for it (BotGateOrders): a use that gathers raises a world state until it is full, a use that
-- spends takes one of what was gathered. wakes: the use calls a creature. guard_entry: the creature that comes to the spawn by itself,
-- put under a long crowd control before the use. The gates themselves are in the compiled guide file.

DELETE FROM `bot_dungeon_gate_stage` WHERE `map_id`=2825 AND `boss_entry`=241812 AND `use_type`='creature' AND `use_entry` IN (244941, 245638, 245698, 245716, 245750, 245821);
INSERT INTO `bot_dungeon_gate_stage` (`map_id`, `boss_entry`, `use_type`, `use_entry`, `part`, `ws_id`, `ws_value`, `wakes`, `guard_entry`, `comment`) VALUES
(2825, 241812, 'creature', 244941, 'gathers', 28803, 6, 1, 245752, 'Berry Bush: a Keen-Eyed Striker comes for the berries by itself'),
(2825, 241812, 'creature', 245638, 'gathers', 28803, 6, 0, 0, 'Salmon Pool'),
(2825, 241812, 'creature', 245698, 'gathers', 28803, 6, 0, 0, 'Salmon Pool'),
(2825, 241812, 'creature', 245716, 'gathers', 28803, 6, 0, 0, 'Barrel of Apples'),
(2825, 241812, 'creature', 245750, 'gathers', 28803, 6, 0, 0, 'Berry Bush'),
(2825, 241812, 'creature', 245821, 'spends', 28803, 6, 0, 0, 'Food Offering urns: each takes one offering');
