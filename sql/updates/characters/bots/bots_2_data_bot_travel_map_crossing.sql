-- The borders between two maps that BotRouter may cross: the terrain is on both maps there and the client has no
-- AreaTrigger.db2 entry, so the server moves the player. A row names its `bot_travel_edge` by content_key, which a new compilation of
-- the travel data keeps, and holds the floor at each end. A border between two maps with no row here is not loaded.

DELETE FROM `bot_travel_map_crossing` WHERE `content_key` IN ('1a28f750083222cf', '1c893f2091b60c72', '3b5a208a15ca4d48', '3f97c4cbf0f2ad61', '4e3ce9e9a685575c', '5dad5cd0024ed565', '5e690da0012a987d', '5f879e0dddea2768', '6b53e779041e062e', '7fad3d3830d639b0', '92ad4f1abbea92a6', 'ade061d9a308b1e7', 'b442ff1ed1c9a13a', 'ba5c0599809fa97b', 'c9e6ab10aaf24b4c');
INSERT INTO `bot_travel_map_crossing` (`content_key`, `src_z`, `dst_z`, `comment`) VALUES
('1a28f750083222cf', 72.5, 253.3, 'data_borders.lua:355 Vaults of Atal\'Utek to The Coiled Isle, west tunnel'),
('1c893f2091b60c72', 162.95, 408.57, 'data_borders.lua:336 Dornogal - The Ringing Deeps, the hole'),
('3b5a208a15ca4d48', -1.4, 102.9, 'data_borders.lua:363 Vaults of Atal\'Utek to The Coiled Isle, north tunnel'),
('3f97c4cbf0f2ad61', 67.9, -36.3, 'data_borders.lua:361 The Coiled Isle to Vaults of Atal\'Utek, north tunnel'),
('4e3ce9e9a685575c', 128.2, 37.6, 'data_borders.lua:369 The Coiled Isle to Vaults of Atal\'Utek, east tunnel'),
('5dad5cd0024ed565', 72.4, 162.8, 'data_borders.lua:371 Vaults of Atal\'Utek to The Coiled Isle, east tunnel'),
('5e690da0012a987d', 292.6, 290.9, 'data_borders.lua:324 The Azure Span to Zaralek Cavern'),
('5f879e0dddea2768', 47.2, 47.7, 'data_borders.lua:98 Silverpine Forest - Ruins of Lordaeron'),
('6b53e779041e062e', 238.6, 237.2, 'data_borders.lua:315 Ohn\'ahran Plains to Zaralek Cavern, south tunnel'),
('7fad3d3830d639b0', 51.8, 51.8, 'data_borders.lua:63 the 8.2.5 Orgrimmar map - Durotar'),
('92ad4f1abbea92a6', 218.5, 37.6, 'data_borders.lua:353 The Coiled Isle to Vaults of Atal\'Utek, west tunnel'),
('ade061d9a308b1e7', 384.4, 385.7, 'data_borders.lua:316 Zaralek Cavern to Ohn\'ahran Plains, south tunnel'),
('b442ff1ed1c9a13a', 127.7, 113, 'data_borders.lua:307 Ohn\'ahran Plains to Zaralek Cavern, north tunnel'),
('ba5c0599809fa97b', 436.1, 436.4, 'data_borders.lua:323 Zaralek Cavern to The Azure Span'),
('c9e6ab10aaf24b4c', 31.4, 30.6, 'data_borders.lua:308 Zaralek Cavern to Ohn\'ahran Plains, north tunnel');
