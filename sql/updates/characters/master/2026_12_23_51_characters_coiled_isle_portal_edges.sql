-- Travel edges of the portals between Astalor's Sanctum in Silvermoon City and Tokka's Landing on the Coiled Isle. The way to the
-- isle has the condition of the portal's spell click: Prey: Anguish Island in the log or rewarded.
-- A new compilation of the travel data deletes the whole table: it has to bring these edges itself.
DELETE FROM `bot_condition` WHERE `owner`='travel' AND `cond_id`=96466;
INSERT INTO `bot_condition` (`owner`,`cond_id`,`alt`,`kind`,`arg1`,`arg2`,`arg3`,`op`,`negate`,`raw`) VALUES
('travel',96466,0,'quest_active',96466,NULL,NULL,NULL,0,NULL),
('travel',96466,1,'quest_completed',96466,NULL,NULL,NULL,0,NULL);

DELETE FROM `bot_travel_edge` WHERE `id` IN (9000009,9000010);
INSERT INTO `bot_travel_edge` (`id`,`kind`,`src_map`,`src_x`,`src_y`,`src_z`,`dst_map`,`dst_x`,`dst_y`,`dst_z`,`two_way`,`faction`,`gate_id`,`db_ref_type`,`db_ref_id`,`spell_id`,`title`,`src_line`,`content_key`,`src_uimap`,`src_floor`,`dst_uimap`,`dst_floor`) VALUES
(9000009,2,0,8510.67,-4931.33,26.53,0,5945,-12071.5,139.2,0,0,96466,1,265506,1295001,'Portal to the Coiled Isle','npc_spellclick_spells:265506','c01ed15e00265506',2393,0,2512,0),
(9000010,2,0,5949.76,-12069.94,139.53,0,8514.5,-4929.5,26.6,0,0,NULL,1,265505,1294999,'Portal to Astalor''s Sanctum','npc_spellclick_spells:265505','c01ed15e00265505',2512,0,2393,0);
