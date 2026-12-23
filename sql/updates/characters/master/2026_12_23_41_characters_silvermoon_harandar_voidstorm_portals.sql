-- Travel edges of the portals between Silvermoon City, The Den in Harandar and Howling Ridge in Voidstorm, and of the Mysterious
-- Rootway's way back. src_line names the WaypointEdge.db2 row; gate = that row's PlayerCondition. Between Silvermoon City and
-- Howling Ridge a completed Midnight campaign (152501) also opens the gate, as the portals' spell conditions do.
-- A new compilation of the travel data deletes the whole table: it has to bring these edges itself.
DELETE FROM `bot_condition` WHERE `owner`='travel' AND `cond_id` IN (148339,152700,152701,152501,137505);
INSERT INTO `bot_condition` (`owner`,`cond_id`,`alt`,`kind`,`arg1`,`arg2`,`arg3`,`op`,`negate`,`raw`) VALUES
('travel',148339,0,'player_condition',148339,NULL,NULL,NULL,0,NULL),
('travel',152700,0,'player_condition',152700,NULL,NULL,NULL,0,NULL),
('travel',152701,0,'player_condition',152701,NULL,NULL,NULL,0,NULL),
('travel',152701,1,'player_condition',152501,NULL,NULL,NULL,0,NULL),
('travel',152501,0,'player_condition',152501,NULL,NULL,NULL,0,NULL),
('travel',137505,0,'player_condition',137505,NULL,NULL,NULL,0,NULL);

DELETE FROM `bot_travel_edge` WHERE `id` BETWEEN 9000001 AND 9000008;
INSERT INTO `bot_travel_edge` (`id`,`kind`,`src_map`,`src_x`,`src_y`,`src_z`,`dst_map`,`dst_x`,`dst_y`,`dst_z`,`two_way`,`faction`,`gate_id`,`db_ref_type`,`db_ref_id`,`spell_id`,`title`,`src_line`,`content_key`,`src_uimap`,`src_floor`,`dst_uimap`,`dst_floor`) VALUES
(9000001,2,0,8500.54,-4372.4,-6.72635,2694,-266.76,-444.85,934.087,0,0,148339,1,241792,1227931,'Rootway to Harandar','WaypointEdge.db2:366','d15664daba075e70',2393,0,2413,0),
(9000002,2,2694,-274.071,-462.616,934.153,0,8485.77,-4361.68,-7.4,0,0,148339,1,244380,1260226,'Eversong Rootway','WaypointEdge.db2:368','d168b80f7ebb950f',2413,0,2393,0),
(9000003,1,0,8536.5,-4325.63,21.7092,2771,895.82,-448.89,-124.024,0,0,152701,2,504395,1214506,'Portal to Voidstorm','WaypointEdge.db2:378','61700e5078052f0d',2393,0,2405,0),
(9000004,1,2771,889.745,-441.314,-123.81,0,8554.22,-4325.56,21.69,0,0,152701,2,523676,1224058,'Portal to Silvermoon','WaypointEdge.db2:374','01dcf13124233b12',2405,0,2393,0),
(9000005,1,2694,-285.512,-434.51,934.046,2771,895.82,-448.89,-124.024,0,0,152501,2,628327,1225695,'Portal to Voidstorm','WaypointEdge.db2:372','6a8a66e9b6c1f5f0',2413,0,2405,0),
(9000006,2,2771,882.469,-456.638,-123.435,2694,-266.76,-444.85,934.087,0,0,152501,1,259832,1228145,'Portal to Harandar','WaypointEdge.db2:373','8bf303e0d999dfb2',2405,0,2413,0),
(9000007,2,2694,-241.535,-2167.84,1175.05,0,7221.25,-4115.19,102.95,0,0,137505,1,241900,1234985,'Eversong Rootway','WaypointEdge.db2:384','997c9981d5da1042',2413,0,2395,0),
(9000008,1,0,8536.5,-4325.63,21.7092,2771,1551.44,1325.19,34.1754,0,0,152700,2,504395,1214506,'Portal to Voidstorm','WaypointEdge.db2:367','5c2fa3a19a89df3c',2393,0,2405,0);

-- Slayer's Rise (UiMap 2444) is a part of Voidstorm (2405) with a UiMap of its own; LibRover's zone data has no border for it.
DELETE FROM `bot_travel_greenborder` WHERE `id`=100002;
INSERT INTO `bot_travel_greenborder` (`id`,`uimap_a`,`uimap_b`,`two_way`,`gate_id`,`content_key`,`src_line`) VALUES
(100002,2405,2444,1,NULL,'c4198577c864ed3c','framework:greenborder');
