-- The way into Huln's War (map 1515) and back: the gossip options of Spiritwalker Ebonhorn, Unng Ak and Jarod Shadowsong
-- (world: bots_2_data_hulns_war.sql). The way in has the condition of Ebonhorn's option.
DELETE FROM `bot_condition` WHERE `owner` = 'travel' AND `cond_id` = 39983;
INSERT INTO `bot_condition` (`owner`,`cond_id`,`alt`,`kind`,`arg1`,`arg2`,`arg3`,`op`,`negate`,`raw`) VALUES
('travel',39983,0,'quest_active',39983,NULL,NULL,NULL,0,NULL),
('travel',39983,1,'quest_completed',39983,NULL,NULL,NULL,0,NULL),
('travel',39983,1,'quest_completed',39992,NULL,NULL,NULL,1,NULL);

DELETE FROM `bot_travel_edge` WHERE `id` BETWEEN 9000101 AND 9000103;
INSERT INTO `bot_travel_edge` (`id`,`kind`,`src_map`,`src_x`,`src_y`,`src_z`,`dst_map`,`dst_x`,`dst_y`,`dst_z`,`two_way`,`faction`,`gate_id`,`db_ref_type`,`db_ref_id`,`title`,`src_line`,`content_key`,`src_uimap`,`src_floor`,`dst_uimap`,`dst_floor`,`gossip_menu_id`,`gossip_option_id`) VALUES
(9000101,4,1220,4057.4,4320.8,675.6,1515,4026.05,-5444.71,116.79,0,0,39983,1,98825,'Ask Spiritwalker Ebonhorn for the story of Huln','framework:hulns_war',LEFT(MD5('hulns_war in'), 16),750,0,697,0,99980001,0),
(9000102,4,1515,3935.03,-4996.42,147.6,1220,4062,4326,675.6,0,0,NULL,1,97891,'Ask Unng Ak to return to Thunder Totem','framework:hulns_war',LEFT(MD5('hulns_war out 97891'), 16),697,0,750,0,99980002,0),
(9000103,4,1515,3451.22,-5101.29,85.3,1220,4062,4326,675.6,0,0,NULL,1,97903,'Ask Jarod Shadowsong to return to Thunder Totem','framework:hulns_war',LEFT(MD5('hulns_war out 97903'), 16),697,0,750,0,99980002,0);
