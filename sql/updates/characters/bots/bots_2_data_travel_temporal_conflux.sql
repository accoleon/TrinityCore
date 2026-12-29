-- The portals between the Temporal Conflux (map 2444) and the time versions of Thaldraszus on map 2512, and those of the race between them
-- (world: bots_2_data_quest_thaldraszus_temporal_conflux.sql).
DELETE FROM `bot_travel_edge` WHERE `id` IN (9000360, 9000361, 9000362, 9000363, 9000364, 9000365, 9000366, 9000367, 9000368, 9000369, 9000370);
INSERT INTO `bot_travel_edge` (`id`,`kind`,`src_map`,`src_x`,`src_y`,`src_z`,`dst_map`,`dst_x`,`dst_y`,`dst_z`,`two_way`,`faction`,`gate_id`,`db_ref_type`,`db_ref_id`,`spell_id`,`title`,`src_line`,`content_key`,`src_uimap`,`src_floor`,`dst_uimap`,`dst_floor`) VALUES
(9000360,1,2444,-1344.9,-2939,1174.7,2512,-1333,-2939,1175,0,0,NULL,2,379055,369203,'Click the Portal to the Primalist Future','framework:temporal_conflux',LEFT(MD5('temporal conflux 0'), 16),2025,0,2085,0),
(9000361,1,2444,-1334.2,-2954.2,1174.5,2512,3104,274,85.2,0,0,NULL,2,379054,363280,'Click the Portal to Azmerloth','framework:temporal_conflux',LEFT(MD5('temporal conflux 1'), 16),2025,0,2092,0),
(9000362,1,2444,-1341.6,-2948.1,1174.6,2512,15538,15510,60,0,0,NULL,2,379058,363296,'Click the Portal to The Gnoll War','framework:temporal_conflux',LEFT(MD5('temporal conflux 2'), 16),2025,0,2090,0),
(9000363,1,2512,-1337,-2932,1175.2,2444,-1351,-2957,1174.5,0,0,NULL,2,9121460,NULL,'Click the Portal to the Temporal Conflux','framework:temporal_conflux',LEFT(MD5('temporal conflux 3'), 16),2085,0,2025,0),
(9000364,1,2512,3102.8,277.8,85.7,2444,-1351,-2957,1174.5,0,0,NULL,2,9121460,NULL,'Click the Portal to the Temporal Conflux','framework:temporal_conflux',LEFT(MD5('temporal conflux 4'), 16),2092,0,2025,0),
(9000365,1,2512,15531,15518,59.8,2444,-1351,-2957,1174.5,0,0,NULL,2,9121460,NULL,'Click the Portal to the Temporal Conflux','framework:temporal_conflux',LEFT(MD5('temporal conflux 5'), 16),2090,0,2025,0),
(9000366,1,2512,-1300,7430,750.7,2444,-1351,-2957,1174.5,0,0,NULL,2,9121460,NULL,'Click the Portal to the Temporal Conflux','framework:temporal_conflux',LEFT(MD5('temporal conflux 6'), 16),2089,0,2025,0),
(9000367,1,2512,-945,7412,711.2,2444,-1351,-2957,1174.5,0,0,NULL,2,9121460,NULL,'Click the Portal to the Temporal Conflux','framework:temporal_conflux',LEFT(MD5('temporal conflux 7'), 16),2089,0,2025,0),
(9000368,1,2512,15968.3,15878.9,93,2512,-7940,1370,2.5,0,0,NULL,2,9121461,NULL,'Click the Time Portal','framework:temporal_conflux',LEFT(MD5('temporal conflux 8'), 16),2090,0,2091,0),
(9000369,1,2512,-7950.2,1378.3,3,2512,955,2090,298.4,0,0,NULL,2,9121462,NULL,'Click the Time Portal','framework:temporal_conflux',LEFT(MD5('temporal conflux 9'), 16),2091,0,2088,0),
(9000370,1,2512,960.6,2096.7,297.7,2512,-1304,7422,750.5,0,0,NULL,2,9121463,NULL,'Click the Time Portal','framework:temporal_conflux',LEFT(MD5('temporal conflux 10'), 16),2088,0,2089,0);
