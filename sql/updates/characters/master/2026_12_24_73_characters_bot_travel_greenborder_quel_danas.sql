-- Walk links between the Isle of Quel'Danas and the Eversong Woods and Silvermoon City beside it, for BotRouter: the introduction
-- ends on the isle. The travel compiler's data has no border for the isle.
DELETE FROM `bot_travel_greenborder` WHERE `id` IN (100003, 100004);
INSERT INTO `bot_travel_greenborder` (`id`,`uimap_a`,`uimap_b`,`two_way`,`gate_id`,`content_key`,`src_line`) VALUES
(100003,2395,2424,1,NULL,LEFT(MD5('greenborder 2395 2424'), 16),'framework:greenborder'),
(100004,2393,2424,1,NULL,LEFT(MD5('greenborder 2393 2424'), 16),'framework:greenborder');
