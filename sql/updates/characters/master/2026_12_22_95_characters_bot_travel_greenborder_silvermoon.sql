-- Walk link between two UiMaps: BotRouter may plan a walk leg from either side to the other.
DELETE FROM `bot_travel_greenborder` WHERE `id`=100001
  OR (`uimap_a`=2393 AND `uimap_b`=2395) OR (`uimap_a`=2395 AND `uimap_b`=2393);
INSERT INTO `bot_travel_greenborder` (`id`,`uimap_a`,`uimap_b`,`two_way`,`gate_id`,`content_key`,`src_line`) VALUES
(100001,2393,2395,1,NULL,'e0f8ceb466734e47','framework:greenborder');
