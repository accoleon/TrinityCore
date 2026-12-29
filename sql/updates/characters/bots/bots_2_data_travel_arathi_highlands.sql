-- The portals to the Arathi Highlands of returning players (map 2927) and back (world: bots_2_data_arathi_highlands_returning_player.sql).
DELETE FROM `bot_travel_edge` WHERE `id` IN (9000420, 9000421, 9000422, 9000423);
INSERT INTO `bot_travel_edge` (`id`,`kind`,`src_map`,`src_x`,`src_y`,`src_z`,`dst_map`,`dst_x`,`dst_y`,`dst_z`,`two_way`,`faction`,`gate_id`,`db_ref_type`,`db_ref_id`,`spell_id`,`title`,`src_line`,`content_key`,`src_uimap`,`src_floor`,`dst_uimap`,`dst_floor`) VALUES
(9000420,1,0,-9013.5,941,68,2927,-1079,-3560.5,50.6,0,1,NULL,2,9121700,NULL,'Click the Portal to the Arathi Highlands','framework:arathi_highlands',LEFT(MD5('arathi highlands 0'), 16),84,0,2451,0),
(9000421,1,1,1452,-4516,19.84,2927,-1079,-3560.5,50.6,0,2,NULL,2,9121700,NULL,'Click the Portal to the Arathi Highlands','framework:arathi_highlands',LEFT(MD5('arathi highlands 1'), 16),85,0,2451,0),
(9000422,1,2927,-1573,-1822,67.6,0,-9077,890,68.3,0,1,NULL,2,9121701,NULL,'Click the Portal to Stormwind','framework:arathi_highlands',LEFT(MD5('arathi highlands 2'), 16),2451,0,84,0),
(9000423,1,2927,-949,-3533,70.5,1,1440,-4505,20.5,0,2,NULL,2,9121702,NULL,'Click the Portal to Orgrimmar','framework:arathi_highlands',LEFT(MD5('arathi highlands 3'), 16),2451,0,85,0);
