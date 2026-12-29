-- The portals between the streets of Dalaran (map 1220) and the Chamber of the Guardian below them (world:
-- bots_2_data_quest_tww_dalaran_intro.sql, gameobjects 9121442 and 9121443).
DELETE FROM `bot_travel_edge` WHERE `id` IN (9000330, 9000331);
INSERT INTO `bot_travel_edge` (`id`,`kind`,`src_map`,`src_x`,`src_y`,`src_z`,`dst_map`,`dst_x`,`dst_y`,`dst_z`,`two_way`,`faction`,`gate_id`,`db_ref_type`,`db_ref_id`,`spell_id`,`title`,`src_line`,`content_key`,`src_uimap`,`src_floor`,`dst_uimap`,`dst_floor`) VALUES
(9000330,1,1220,-835,4470,588.85,1220,-851,4474,735.9,0,0,NULL,2,9121442,NULL,'Click the Portal to the City of Dalaran','framework:dalaran_guardian',LEFT(MD5('dalaran guardian up'), 16),629,12,627,10),
(9000331,1,1220,-846,4470,735.9,1220,-839,4463,589,0,0,NULL,2,9121443,NULL,'Click the Portal to the Chamber of the Guardian','framework:dalaran_guardian',LEFT(MD5('dalaran guardian down'), 16),627,10,629,12);
