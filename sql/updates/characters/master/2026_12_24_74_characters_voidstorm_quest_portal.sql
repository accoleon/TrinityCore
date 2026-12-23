-- The Portal to Voidstorm carries a player whose No Fear of the Dark (86549) is ready to turn in beyond it, at The Ingress.
DELETE FROM `bot_condition` WHERE `owner` = 'travel' AND `cond_id` = 152700 AND `alt` = 1;
INSERT INTO `bot_condition` (`owner`, `cond_id`, `alt`, `kind`, `arg1`, `arg2`, `arg3`, `op`, `negate`, `raw`) VALUES
('travel', 152700, 1, 'quest_ready', 86549, NULL, NULL, NULL, 0, NULL);
