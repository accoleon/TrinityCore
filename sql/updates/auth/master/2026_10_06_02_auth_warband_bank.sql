-- Item 346 phase 3a: account-wide warband bank storage (auth database, battlenetAccountId keyed).
-- Ported single-realm from the stefalwow fork's Warband_bank_auth.sql. The fork's
-- INSERT ... SELECT + DROP tail targets per-realm `characters`.`account_bank_*` tables this
-- tree never had, so only the three CREATEs are ported.

CREATE TABLE IF NOT EXISTS `account_bank_tab_settings` (
  `battlenetAccountId` int unsigned NOT NULL,
  `tabId` tinyint unsigned NOT NULL,
  `name` varchar(16) NOT NULL DEFAULT '',
  `icon` varchar(64) NOT NULL DEFAULT '',
  `description` varchar(2048) NOT NULL DEFAULT '',
  `depositFlags` int NOT NULL DEFAULT '0',
  PRIMARY KEY (`battlenetAccountId`, `tabId`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE IF NOT EXISTS `account_bank_item` (
  `battlenetAccountId` int unsigned NOT NULL,
  `bag` tinyint unsigned NOT NULL COMMENT 'tab index (0-4)',
  `slot` tinyint unsigned NOT NULL COMMENT 'slot within tab (0-97)',
  `item` bigint unsigned NOT NULL,
  `sourceRealm` int unsigned NOT NULL COMMENT 'realm whose characters database holds the item_instance row',
  PRIMARY KEY (`battlenetAccountId`, `bag`, `slot`),
  -- NOT unique: sibling realms issue the same numeric item guids
  KEY `idx_item` (`item`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE IF NOT EXISTS `account_bank_coinage` (
  `battlenetAccountId` int unsigned NOT NULL,
  `coinage` bigint unsigned NOT NULL DEFAULT '0',
  PRIMARY KEY (`battlenetAccountId`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
