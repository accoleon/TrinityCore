-- The Illidari Gateways between Voidstorm and Eredath on Argus (world: bots_2_data_voidstorm_truth_of_the_past.sql). The gates are
-- the visibility conditions of the two objects: to Argus from Truth of the Past (92505) until A More Potent Foe (92507) is rewarded,
-- to Voidstorm from Truth of the Past on.
DELETE FROM `bot_condition` WHERE `owner` = 'travel' AND `cond_id` IN (92505, 92507);
INSERT INTO `bot_condition` (`owner`,`cond_id`,`alt`,`kind`,`arg1`,`arg2`,`arg3`,`op`,`negate`,`raw`) VALUES
('travel',92505,0,'quest_active',92505,NULL,NULL,NULL,0,NULL),
('travel',92505,1,'quest_completed',92505,NULL,NULL,NULL,0,NULL),
('travel',92505,1,'quest_completed',92507,NULL,NULL,NULL,1,NULL),
('travel',92507,0,'quest_active',92505,NULL,NULL,NULL,0,NULL),
('travel',92507,1,'quest_completed',92505,NULL,NULL,NULL,0,NULL);

DELETE FROM `bot_travel_edge` WHERE `id` IN (9000300, 9000301);
INSERT INTO `bot_travel_edge` (`id`,`kind`,`src_map`,`src_x`,`src_y`,`src_z`,`dst_map`,`dst_x`,`dst_y`,`dst_z`,`two_way`,`faction`,`gate_id`,`db_ref_type`,`db_ref_id`,`spell_id`,`title`,`src_line`,`content_key`,`src_uimap`,`src_floor`,`dst_uimap`,`dst_floor`) VALUES
(9000300,1,2771,878.86,-605.79,-131.45,1669,6326,9817,-26.62,0,0,92505,2,579120,1257564,'Click the Illidari Gateway to Argus','gameobject:99402300',LEFT(MD5('illidari gateway to argus'), 16),2405,0,882,0),
(9000301,1,1669,6331.53,9810.75,-26.62,2771,882.5,-610,-131.4,0,0,92507,2,580116,1258057,'Click the Illidari Gateway to Voidstorm','gameobject:99402301',LEFT(MD5('illidari gateway to voidstorm'), 16),882,0,2405,0);
