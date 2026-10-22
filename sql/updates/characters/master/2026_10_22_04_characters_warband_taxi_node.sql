-- Account-wide taxi nodes become one row per node, written with INSERT IGNORE only, so a character's
-- own mask can never remove a node another character of the account learned.
CREATE TABLE IF NOT EXISTS `warband_taxi_node` (
  `battlenetAccountId` int unsigned NOT NULL,
  `nodeId` int unsigned NOT NULL,
  PRIMARY KEY (`battlenetAccountId`, `nodeId`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- taximask text = TaxiMask bytes as space-separated decimals; byte i bit b = node i*8+b+1
INSERT IGNORE INTO `warband_taxi_node` (`battlenetAccountId`, `nodeId`)
WITH RECURSIVE `idx` (`n`) AS (
  SELECT 0 UNION ALL SELECT `n` + 1 FROM `idx` WHERE `n` < 900
)
SELECT m.`battlenetAccountId`, w.`n` * 8 + b.`n` + 1
FROM `warband_taxi_mask` m
JOIN `idx` w ON w.`n` <= CHAR_LENGTH(TRIM(m.`taximask`)) - CHAR_LENGTH(REPLACE(TRIM(m.`taximask`), ' ', ''))
JOIN `idx` b ON b.`n` < 8
WHERE (CAST(SUBSTRING_INDEX(SUBSTRING_INDEX(TRIM(m.`taximask`), ' ', w.`n` + 1), ' ', -1) AS UNSIGNED) >> b.`n`) & 1 = 1;

DROP TABLE IF EXISTS `warband_taxi_mask`;
