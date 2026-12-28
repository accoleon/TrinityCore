-- The Portal to Orgrimmar in Azsuna (world: bots_2_data_azsuna_orgrimmar_portal.sql).
DELETE FROM `bot_travel_edge` WHERE `id` = 9000221;
INSERT INTO `bot_travel_edge` (`id`,`kind`,`src_map`,`src_x`,`src_y`,`src_z`,`dst_map`,`dst_x`,`dst_y`,`dst_z`,`two_way`,`faction`,`gate_id`,`db_ref_type`,`db_ref_id`,`spell_id`,`title`,`src_line`,`content_key`,`src_uimap`,`src_floor`,`dst_uimap`,`dst_floor`) VALUES
(9000221,1,1220,-9.5,6756.6,NULL,1,1445.24,-4499.54,NULL,0,2,NULL,2,325978,17609,'Click the Portal to Orgrimmar','data_transit.lua:2205',LEFT(MD5('azsuna orgrimmar portal'), 16),630,0,85,1);
