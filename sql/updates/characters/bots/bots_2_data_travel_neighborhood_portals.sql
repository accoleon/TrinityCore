-- The neighborhoods' portals to the capitals (world: bots_2_data_exiles_reach_housing_skip.sql), the way out of
-- maps 2735 and 2736 for a bot that took the housing skip.
DELETE FROM `bot_travel_edge` WHERE `id` IN (9000201, 9000202);
INSERT INTO `bot_travel_edge` (`id`,`kind`,`src_map`,`src_x`,`src_y`,`src_z`,`dst_map`,`dst_x`,`dst_y`,`dst_z`,`two_way`,`faction`,`gate_id`,`db_ref_type`,`db_ref_id`,`spell_id`,`title`,`src_line`,`content_key`,`src_uimap`,`src_floor`,`dst_uimap`,`dst_floor`) VALUES
(9000201,1,2735,3806.18,-159.785,192.54,0,-9041.61,917.32,66.69,0,1,NULL,2,543405,1235764,'Click the Portal to Stormwind','gameobject:99936001',LEFT(MD5('neighborhood portal 2735'), 16),2352,0,84,0),
(9000202,1,2736,2092.12,189.679,176.748,1,1445.21,-4499.56,18.31,0,2,NULL,2,531766,1235764,'Click the Portal to Orgrimmar','gameobject:99936002',LEFT(MD5('neighborhood portal 2736'), 16),2351,0,85,0);
