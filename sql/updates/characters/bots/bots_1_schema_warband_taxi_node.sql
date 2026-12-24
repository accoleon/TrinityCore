CREATE TABLE IF NOT EXISTS `warband_taxi_node` (
  `battlenetAccountId` int unsigned NOT NULL,
  `nodeId` int unsigned NOT NULL,
  PRIMARY KEY (`battlenetAccountId`,`nodeId`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
