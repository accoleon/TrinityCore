-- The movement abilities a bot spends on a keystone run's walks between two pulls (`BotPaceOrders`): by spec (0: every spec; a spec's
-- own row replaces it), in the order they are tried. min_yd: the least walk left; kept_for: the fight it has to be back for, need_s
-- seconds into it; charges_kept: the charges the next fight finds.
CREATE TABLE IF NOT EXISTS `bot_walk_pace` (
  `spec_id` int unsigned NOT NULL DEFAULT 0,
  `ordinal` tinyint unsigned NOT NULL,
  `spell` int unsigned NOT NULL,
  `min_yd` float NOT NULL,
  `kept_for` enum('none','fight','boss') NOT NULL DEFAULT 'none',
  `need_s` int unsigned NOT NULL DEFAULT 0,
  `charges_kept` int NOT NULL DEFAULT 0,
  `comment` varchar(120) NOT NULL DEFAULT '',
  PRIMARY KEY (`spec_id`,`ordinal`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
DELETE FROM `bot_walk_pace`;
INSERT INTO `bot_walk_pace` (`spec_id`,`ordinal`,`spell`,`min_yd`,`kept_for`,`need_s`,`charges_kept`,`comment`) VALUES
(0,1,2645,25,'none',0,0,'Ghost Wolf'),
(0,2,58875,40,'boss',30,0,'Spirit Walk'),
(0,3,106898,60,'boss',60,0,'Stampeding Roar: the tank and half of the party beside the Druid'),
(0,4,252216,40,'none',0,0,'Tiger Dash'),
(0,5,1850,60,'boss',60,0,'Dash'),
(0,6,2983,50,'boss',60,0,'Sprint'),
(0,7,6544,40,'fight',5,0,'Heroic Leap: back as the next pack is reached'),
(0,8,190784,40,'boss',20,1,'Divine Steed'),
(0,9,48265,40,'boss',20,0,'Death''s Advance'),
(0,10,195072,30,'none',0,1,'Fel Rush'),
(0,11,189110,40,'none',0,1,'Infernal Strike'),
(0,12,212653,30,'none',0,1,'Shimmer'),
(0,13,1953,30,'fight',0,0,'Blink'),
(0,14,121536,40,'none',0,1,'Angelic Feather'),
(0,15,186257,50,'boss',60,0,'Aspect of the Cheetah'),
(0,16,358267,40,'none',0,1,'Hover'),
(0,17,116841,40,'fight',10,0,'Tiger''s Lust'),
(0,18,115008,30,'none',0,1,'Chi Torpedo'),
(0,19,109132,30,'none',0,1,'Roll'),
(268,1,116841,40,'fight',6,0,'Tiger''s Lust: a Brewmaster''s gather uses it 6 s after its first tag'),
(268,2,115008,30,'none',0,2,'Chi Torpedo: the next gather uses two'),
(268,3,109132,30,'none',0,2,'Roll: the next gather uses two');
