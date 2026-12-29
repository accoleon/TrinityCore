-- The rides of The Rookery (world: bots_2_data_the_rookery_calling_the_stormriders.sql): Baelgrim's option into map 2648, the
-- Stormrook up to the platform, the Stormrook Feather down to the Voidstone Monstrosity, and the Stormrook back out.
DELETE FROM `bot_travel_edge` WHERE `id` BETWEEN 9000310 AND 9000313;
INSERT INTO `bot_travel_edge` (`id`,`kind`,`src_map`,`src_x`,`src_y`,`src_z`,`dst_map`,`dst_x`,`dst_y`,`dst_z`,`two_way`,`faction`,`gate_id`,`db_ref_type`,`db_ref_id`,`spell_id`,`title`,`src_line`,`content_key`,`src_uimap`,`src_floor`,`dst_uimap`,`dst_floor`,`gossip_menu_id`,`gossip_option_id`) VALUES
(9000310,4,2552,2800,-2209,266.9,2648,2799.96,-2174.89,266.837,0,0,NULL,1,222177,NULL,'Talk to Baelgrim to enter The Rookery','creature:99640000',LEFT(MD5('the rookery baelgrim'), 16),2339,0,2315,0,10222177,0),
(9000311,2,2648,2799.48,-2066.84,249.741,2648,2800,-1655,331,0,0,NULL,1,209538,NULL,'Ride the Stormrook to the platform','creature:10001841',LEFT(MD5('the rookery stormrook up'), 16),2315,0,2319,0,NULL,NULL),
(9000312,2,2648,2806,-1668,331.8,2648,2800,-1652,8.8,0,0,NULL,1,217339,NULL,'Take the Stormrook Feather down','creature:99640001',LEFT(MD5('the rookery feather down'), 16),2319,0,2320,0,NULL,NULL),
(9000313,2,2648,2847.73,-1601.84,9.1,2552,2800,-2206,266.9,0,0,NULL,1,222818,NULL,'Ride the Stormrook out of The Rookery','creature:99640002',LEFT(MD5('the rookery stormrook out'), 16),2320,0,2339,0,NULL,NULL);
