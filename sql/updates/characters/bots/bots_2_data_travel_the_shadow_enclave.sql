-- The Shadow Enclave (world: bots_2_data_the_shadow_enclave_void_walk_with_me.sql): the fog wall's option into map 2952, offered while
-- Void Walk With Me (86636) is in the quest log, and the Leave Delve portals at the entry and behind Lord Antenorian.
DELETE FROM `bot_condition` WHERE `owner`='travel' AND `cond_id`=86636;
INSERT INTO `bot_condition` (`owner`,`cond_id`,`alt`,`kind`,`arg1`,`arg2`,`arg3`,`op`,`negate`,`raw`) VALUES
('travel',86636,0,'quest_active',86636,NULL,NULL,NULL,0,NULL);
DELETE FROM `bot_travel_edge` WHERE `id` BETWEEN 9000330 AND 9000332;
INSERT INTO `bot_travel_edge` (`id`,`kind`,`src_map`,`src_x`,`src_y`,`src_z`,`dst_map`,`dst_x`,`dst_y`,`dst_z`,`two_way`,`faction`,`gate_id`,`db_ref_type`,`db_ref_id`,`spell_id`,`title`,`src_line`,`content_key`,`src_uimap`,`src_floor`,`dst_uimap`,`dst_floor`,`gossip_menu_id`,`gossip_option_id`) VALUES
(9000330,4,0,4744,-4149,22.4,2952,-17.399,233.831,265.446,0,0,86636,1,212407,NULL,'Enter The Shadow Enclave','creature:99992339',LEFT(MD5('the shadow enclave enter'), 16),2395,0,2502,0,10212407,0),
(9000331,1,2952,-8,239.5,267.2,0,4781.7,-4120.3,31.3,0,0,NULL,2,408227,NULL,'Leave The Shadow Enclave','gameobject:99940300',LEFT(MD5('the shadow enclave leave entry'), 16),2502,0,2395,0,NULL,NULL),
(9000332,1,2952,152,-65,218.2,0,4781.7,-4120.3,31.3,0,0,NULL,2,408227,NULL,'Leave The Shadow Enclave','gameobject:99940301',LEFT(MD5('the shadow enclave leave boss'), 16),2502,0,2395,0,NULL,NULL);
