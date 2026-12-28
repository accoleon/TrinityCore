-- The Portal to Orgrimmar in Dornogal (428729), the Horde's twin of the Portal to Stormwind (edge 7), behind the same condition.
DELETE FROM `bot_travel_edge` WHERE `id` = 9000232;
INSERT INTO `bot_travel_edge` (`id`,`kind`,`src_map`,`src_x`,`src_y`,`src_z`,`dst_map`,`dst_x`,`dst_y`,`dst_z`,`two_way`,`faction`,`gate_id`,`db_ref_type`,`db_ref_id`,`spell_id`,`title`,`src_line`,`content_key`,`src_uimap`,`src_floor`,`dst_uimap`,`dst_floor`) VALUES
(9000232,1,2552,2918.69,-2334.54,NULL,1,1445.24,-4499.54,NULL,0,2,1596035985,2,428729,370494,'Click the Portal to Orgrimmar','data_transit.lua:506',LEFT(MD5('dornogal orgrimmar portal'), 16),2339,0,85,1);
