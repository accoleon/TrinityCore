-- What a dungeon gate's uses do for it (`BotGateOrders`): a use that gathers raises a world state until it is full, a use that
-- spends takes one of what was gathered. Uses with a row are shared out among the free members; `wakes` marks a use that calls a
-- creature, asked only near the puller. Separate from `bot_dungeon_gate`, which the guide compiler rewrites.
CREATE TABLE IF NOT EXISTS `bot_dungeon_gate_stage` (
  `map_id` INT UNSIGNED NOT NULL,
  `boss_entry` INT UNSIGNED NOT NULL,
  `use_type` ENUM('gameobject','creature') NOT NULL,
  `use_entry` INT UNSIGNED NOT NULL,
  `part` ENUM('gathers','spends') NOT NULL,
  `ws_id` INT UNSIGNED NOT NULL COMMENT 'the world state that counts what is gathered',
  `ws_value` INT NOT NULL COMMENT 'its full value: the uses of each part the gate needs',
  `wakes` TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT 'the use calls a creature onto its user',
  `comment` VARCHAR(255) NOT NULL DEFAULT '',
  PRIMARY KEY (`map_id`, `boss_entry`, `use_type`, `use_entry`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COMMENT='Bots: the stages of a dungeon gate''s uses';

DELETE FROM `bot_dungeon_gate_stage` WHERE `map_id` = 2825 AND `boss_entry` = 241812;
INSERT INTO `bot_dungeon_gate_stage` (`map_id`,`boss_entry`,`use_type`,`use_entry`,`part`,`ws_id`,`ws_value`,`wakes`,`comment`) VALUES
(2825,241812,'creature',244941,'gathers',28803,6,1,'Berry Bush: a Keen-Eyed Striker comes for the berries'),
(2825,241812,'creature',245750,'gathers',28803,6,1,'Berry Bush: a Keen-Eyed Striker comes for the berries'),
(2825,241812,'creature',245638,'gathers',28803,6,0,'Salmon Pool'),
(2825,241812,'creature',245698,'gathers',28803,6,0,'Salmon Pool'),
(2825,241812,'creature',245716,'gathers',28803,6,0,'Barrel of Apples'),
(2825,241812,'creature',245821,'spends',28803,6,0,'Food Offering urns: each takes one offering');
