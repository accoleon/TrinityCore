-- DisplaySeason.db2 store (HOTFIX_SEL_DISPLAY_SEASON): the tables the hotfix selects read.
-- Empty; the base DB2 file carries the data. One row per season: the id SMSG_SEASON_INFO sends and the
-- Mythic+ display season number ModifierTree type 250 compares.

CREATE TABLE IF NOT EXISTS `display_season` (
  `Name` text COLLATE utf8mb4_unicode_ci,
  `ID` int unsigned NOT NULL DEFAULT '0',
  `Season` int NOT NULL DEFAULT '0',
  `ExpansionSeason` int NOT NULL DEFAULT '0',
  `Expansion` int NOT NULL DEFAULT '0',
  `Unknown5` int NOT NULL DEFAULT '0',
  `Unknown6` int NOT NULL DEFAULT '0',
  `VerifiedBuild` int NOT NULL DEFAULT '0',
  PRIMARY KEY (`ID`,`VerifiedBuild`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE IF NOT EXISTS `display_season_locale` (
  `ID` int unsigned NOT NULL DEFAULT '0',
  `locale` varchar(4) COLLATE utf8mb4_unicode_ci NOT NULL,
  `Name_lang` text COLLATE utf8mb4_unicode_ci,
  `VerifiedBuild` int NOT NULL DEFAULT '0',
  PRIMARY KEY (`ID`,`locale`,`VerifiedBuild`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
