CREATE TABLE IF NOT EXISTS `bot_heal_model_role` (
  `role` varchar(8) COLLATE utf8mb4_unicode_ci NOT NULL,
  `presence` double NOT NULL,
  PRIMARY KEY (`role`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
