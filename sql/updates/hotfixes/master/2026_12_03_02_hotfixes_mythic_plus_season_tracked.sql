-- MythicPlusSeasonTrackedAffix.db2 and MythicPlusSeasonTrackedMap.db2 stores (HOTFIX_SEL_MYTHIC_PLUS_SEASON_TRACKED_AFFIX,
-- HOTFIX_SEL_MYTHIC_PLUS_SEASON_TRACKED_MAP): the tables the hotfix selects read. Empty; the base DB2 files carry the data:
-- the affixes and the MapChallengeMode dungeons of each DisplaySeason.

CREATE TABLE IF NOT EXISTS `mythic_plus_season_tracked_affix` (
  `ID` int unsigned NOT NULL DEFAULT '0',
  `KeystoneAffixID` int NOT NULL DEFAULT '0',
  `BonusRating` int NOT NULL DEFAULT '0',
  `Unknown910` int NOT NULL DEFAULT '0',
  `DisplaySeasonID` int unsigned NOT NULL DEFAULT '0',
  `VerifiedBuild` int NOT NULL DEFAULT '0',
  PRIMARY KEY (`ID`,`VerifiedBuild`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE IF NOT EXISTS `mythic_plus_season_tracked_map` (
  `ID` int unsigned NOT NULL DEFAULT '0',
  `MapChallengeModeID` int NOT NULL DEFAULT '0',
  `DisplaySeasonID` int unsigned NOT NULL DEFAULT '0',
  `VerifiedBuild` int NOT NULL DEFAULT '0',
  PRIMARY KEY (`ID`,`VerifiedBuild`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- DisplaySeasonID is the parent index of both files, which the DB2 loader reads unsigned.
ALTER TABLE `mythic_plus_season_tracked_affix` MODIFY `DisplaySeasonID` int unsigned NOT NULL DEFAULT '0';
ALTER TABLE `mythic_plus_season_tracked_map` MODIFY `DisplaySeasonID` int unsigned NOT NULL DEFAULT '0';
