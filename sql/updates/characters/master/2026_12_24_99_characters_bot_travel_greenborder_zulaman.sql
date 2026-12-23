-- Walk link between Eversong Woods and Zul'Aman for BotRouter: the two zones are walkable from one another and the travel
-- compiler's data has no border between them.
DELETE FROM `bot_travel_greenborder` WHERE `id` = 100005 OR (`uimap_a` = 2395 AND `uimap_b` = 2437) OR (`uimap_a` = 2437 AND `uimap_b` = 2395);
INSERT INTO `bot_travel_greenborder` (`id`,`uimap_a`,`uimap_b`,`two_way`,`gate_id`,`content_key`,`src_line`) VALUES
(100005,2395,2437,1,NULL,LEFT(MD5('greenborder 2395 2437'), 16),'framework:greenborder');
