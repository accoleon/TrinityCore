-- The Portal to Azsuna (gameobject 323850, spell 296901) in the Orgrimmar portal room: the Horde's way to the Broken Isles, as edge 72
-- is the Alliance's from Stormwind City. Its end is the spell's own destination.

DELETE FROM `bot_travel_edge` WHERE `id`=9000104;
INSERT INTO `bot_travel_edge` (`id`,`kind`,`src_map`,`src_x`,`src_y`,`src_z`,`dst_map`,`dst_x`,`dst_y`,`dst_z`,`two_way`,`faction`,`gate_id`,`db_ref_type`,`db_ref_id`,`spell_id`,`title`,`src_line`,`content_key`,`src_uimap`,`src_floor`,`dst_uimap`,`dst_floor`) VALUES
(9000104,1,1,1448.64,-4531.02,NULL,1220,-11.11,6746.19,NULL,0,2,NULL,2,323850,296901,'Click the Portal to Azsuna in the Portal Room','framework:azsuna_portal',LEFT(MD5('azsuna_portal orgrimmar'), 16),85,1,630,0);
