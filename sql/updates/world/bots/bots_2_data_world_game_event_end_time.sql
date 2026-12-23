-- Lift the past end_time that stops holiday-linked and recurring game_event rows from activating.

UPDATE `game_event` SET `end_time`='2037-12-31 23:59:59' WHERE `eventEntry` IN (1, 2, 3, 7, 8, 9, 10, 11, 12, 14, 15, 16, 18, 19, 20, 21, 23, 24, 25, 26, 27, 28, 29, 30, 32, 33, 50, 51, 53, 54, 62, 63, 64, 65, 67, 68, 69, 73, 76, 79, 80, 81);
UPDATE `game_event` SET `start_time`='2026-12-31 06:00:00', `end_time`='2037-12-31 23:59:59' WHERE `eventEntry`=6;
UPDATE `game_event` SET `start_time`='2026-09-30 23:01:00', `end_time`='2037-12-31 23:59:59' WHERE `eventEntry`=34;
UPDATE `game_event` SET `start_time`='2026-11-01 00:01:00', `end_time`='2037-12-31 23:59:59' WHERE `eventEntry`=35;
UPDATE `game_event` SET `start_time`='2026-12-01 00:01:00', `end_time`='2037-12-31 23:59:59' WHERE `eventEntry`=36;
UPDATE `game_event` SET `start_time`='2026-01-01 00:01:00', `end_time`='2037-12-31 23:59:59' WHERE `eventEntry`=37;
UPDATE `game_event` SET `start_time`='2026-02-01 00:01:00', `end_time`='2037-12-31 23:59:59' WHERE `eventEntry`=38;
UPDATE `game_event` SET `start_time`='2026-03-01 00:01:00', `end_time`='2037-12-31 23:59:59' WHERE `eventEntry`=39;
UPDATE `game_event` SET `start_time`='2026-03-31 23:01:00', `end_time`='2037-12-31 23:59:59' WHERE `eventEntry`=40;
UPDATE `game_event` SET `start_time`='2026-04-30 23:01:00', `end_time`='2037-12-31 23:59:59' WHERE `eventEntry`=41;
UPDATE `game_event` SET `start_time`='2026-05-31 23:01:00', `end_time`='2037-12-31 23:59:59' WHERE `eventEntry`=42;
UPDATE `game_event` SET `start_time`='2026-06-30 23:01:00', `end_time`='2037-12-31 23:59:59' WHERE `eventEntry`=43;
UPDATE `game_event` SET `start_time`='2026-07-31 23:01:00', `end_time`='2037-12-31 23:59:59' WHERE `eventEntry`=44;
UPDATE `game_event` SET `start_time`='2026-08-31 23:01:00', `end_time`='2037-12-31 23:59:59' WHERE `eventEntry`=45;
UPDATE `game_event` SET `start_time`='2026-12-25 05:00:00', `end_time`='2037-12-31 23:59:59' WHERE `eventEntry`=52;
UPDATE `game_event` SET `start_time`='2026-07-04 08:00:00', `end_time`='2037-12-31 23:59:59' WHERE `eventEntry`=72;
UPDATE `game_event` SET `start_time`='2026-03-20 06:00:00', `end_time`='2037-12-31 23:59:59' WHERE `eventEntry`=78;
