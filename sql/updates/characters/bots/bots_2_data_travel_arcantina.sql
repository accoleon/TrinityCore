-- The portal inside the Arcantina, the only way out of it (world: bots_2_data_arator_journey_arcantina.sql).
DELETE FROM `bot_travel_edge` WHERE `id`=9000320;
INSERT INTO `bot_travel_edge` (`id`,`kind`,`src_map`,`src_x`,`src_y`,`src_z`,`dst_map`,`dst_x`,`dst_y`,`dst_z`,`two_way`,`faction`,`gate_id`,`db_ref_type`,`db_ref_id`,`spell_id`,`title`,`src_line`,`content_key`,`src_uimap`,`src_floor`,`dst_uimap`,`dst_floor`) VALUES
(9000320,1,2195,5.2,54,1.4,0,8449.3,-4917,54.3,0,0,NULL,2,584668,1286309,'Click the Portal to Silvermoon City','gameobject:99936106',LEFT(MD5('arcantina portal to silvermoon'), 16),2541,0,2393,0);
