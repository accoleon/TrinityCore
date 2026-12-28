-- Map 2731 (Dalaran, The War Within): the client's map data puts the plaza on the uiMaps of the sewers (2306) and the
-- tunnel (2307) as well as on the city's (2305). The plaza is one floor: a walk between these uiMaps there needs no stairs.
-- 9000260 and 9000261 stand on the terrace over the tunnel, where 80321 plays.
DELETE FROM `bot_travel_edge` WHERE `id` BETWEEN 9000222 AND 9000231 OR `id` IN (9000260, 9000261);
INSERT INTO `bot_travel_edge` (`id`,`kind`,`src_map`,`src_x`,`src_y`,`src_z`,`dst_map`,`dst_x`,`dst_y`,`dst_z`,`two_way`,`faction`,`gate_id`,`db_ref_type`,`db_ref_id`,`title`,`src_line`,`content_key`,`src_uimap`,`src_floor`,`dst_uimap`,`dst_floor`,`src_radius`,`dst_radius`) VALUES
(9000222,13,2731,2318.9,-1452,2034,2731,2318.9,-1452,2034,1,0,NULL,0,0,'Cross the plaza','framework:dalaran_plaza',LEFT(MD5('dalaran plaza 1'), 16),2305,0,2306,1,7,7),
(9000223,13,2731,2259,-1442,2036.5,2731,2259,-1442,2036.5,1,0,NULL,0,0,'Cross the plaza','framework:dalaran_plaza',LEFT(MD5('dalaran plaza 2'), 16),2305,0,2306,1,7,7),
(9000224,13,2731,2192,-1325,2044.6,2731,2192,-1325,2044.6,1,0,NULL,0,0,'Cross the plaza','framework:dalaran_plaza',LEFT(MD5('dalaran plaza 3'), 16),2305,0,2306,1,7,7),
(9000225,13,2731,2264,-1381,2036.1,2731,2264,-1381,2036.1,1,0,NULL,0,0,'Cross the plaza','framework:dalaran_plaza',LEFT(MD5('dalaran plaza 4'), 16),2305,0,2306,1,7,7),
(9000226,13,2731,2294,-1518,2030,2731,2294,-1518,2030,1,0,NULL,0,0,'Cross the plaza','framework:dalaran_plaza',LEFT(MD5('dalaran plaza 5'), 16),2305,0,2306,1,7,7),
(9000227,13,2731,2318.9,-1452,2034,2731,2318.9,-1452,2034,1,0,NULL,0,0,'Cross the plaza','framework:dalaran_plaza',LEFT(MD5('dalaran plaza 6'), 16),2305,0,2307,1,7,7),
(9000228,13,2731,2259,-1442,2036.5,2731,2259,-1442,2036.5,1,0,NULL,0,0,'Cross the plaza','framework:dalaran_plaza',LEFT(MD5('dalaran plaza 7'), 16),2305,0,2307,1,7,7),
(9000229,13,2731,2192,-1325,2044.6,2731,2192,-1325,2044.6,1,0,NULL,0,0,'Cross the plaza','framework:dalaran_plaza',LEFT(MD5('dalaran plaza 8'), 16),2305,0,2307,1,7,7),
(9000230,13,2731,2264,-1381,2036.1,2731,2264,-1381,2036.1,1,0,NULL,0,0,'Cross the plaza','framework:dalaran_plaza',LEFT(MD5('dalaran plaza 9'), 16),2305,0,2307,1,7,7),
(9000231,13,2731,2294,-1518,2030,2731,2294,-1518,2030,1,0,NULL,0,0,'Cross the plaza','framework:dalaran_plaza',LEFT(MD5('dalaran plaza 10'), 16),2305,0,2307,1,7,7),
(9000260,13,2731,2394.8,-1399.1,2032,2731,2394.8,-1399.1,2032,1,0,NULL,0,0,'Cross the plaza','framework:dalaran_plaza',LEFT(MD5('dalaran plaza 11'), 16),2305,0,2306,1,7,7),
(9000261,13,2731,2394.8,-1399.1,2032,2731,2394.8,-1399.1,2032,1,0,NULL,0,0,'Cross the plaza','framework:dalaran_plaza',LEFT(MD5('dalaran plaza 12'), 16),2305,0,2307,1,7,7);
