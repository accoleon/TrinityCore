-- The Peak of Serenity (map 870) is a travel region of its own with no way out for a bot without a portal: its slope to the south-west joins
-- it to the rest of Kun-Lai Summit, both ways.
DELETE FROM `bot_travel_edge` WHERE `id`=9000424;
INSERT INTO `bot_travel_edge` (`id`,`kind`,`src_map`,`src_x`,`src_y`,`src_z`,`dst_map`,`dst_x`,`dst_y`,`dst_z`,`two_way`,`faction`,`gate_id`,`db_ref_type`,`db_ref_id`,`spell_id`,`title`,`src_line`,`content_key`,`src_uimap`,`src_floor`,`dst_uimap`,`dst_floor`) VALUES
(9000424,13,870,3700,1600,842.08,870,3600,1500,820.77,1,0,NULL,0,0,NULL,'Cross the slope of the Peak of Serenity','framework:peak_of_serenity',LEFT(MD5('peak of serenity 0'), 16),379,0,379,0);
