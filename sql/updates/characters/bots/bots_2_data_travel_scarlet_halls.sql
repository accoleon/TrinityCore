-- The portal in the Scarlet Monastery to the Scarlet Halls of "Arator's Journey" (map 2857): areatrigger spawn 99880015 leads a
-- player of these quests in. A character that left the halls walks in again.
DELETE FROM `bot_travel_edge` WHERE `id`=9000262;
INSERT INTO `bot_travel_edge` (`id`,`kind`,`src_map`,`src_x`,`src_y`,`src_z`,`dst_map`,`dst_x`,`dst_y`,`dst_z`,`two_way`,`faction`,`gate_id`,`db_ref_type`,`db_ref_id`,`title`,`src_line`,`content_key`,`src_uimap`,`src_floor`,`dst_uimap`,`dst_floor`,`src_radius`,`walk_mode`) VALUES
(9000262,12,0,2864.82,-823.42,160.33,2857,1067.8,509.6,2.95,0,0,NULL,0,0,'Enter the portal','framework:scarlet_halls',LEFT(MD5('scarlet halls portal'), 16),19,0,2438,0,5,'PORTAL');
