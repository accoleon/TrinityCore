-- ============================================================================
-- Trading Post (Perks) + Club Finder / SocialClub character data
--
-- Ported from third-party-cores/stefalwow (DoomcoreCustom fork), sql/custom/characters:
--   TradingPostClubFinder/TradingPostClubFinderTables_Characters.sql
--   SocialClub/SocialClub_characters.sql
--
-- Adaptations (listed in docs/evidence/tp360/EVIDENCE.md):
--   * the source's plain `ALTER TABLE guild ADD flags` is wrapped in an
--     information_schema guard so a re-apply does not fail on "Duplicate column".
-- All other statements are already idempotent (DROP/CREATE, CREATE IF NOT EXISTS).
-- The SocialClub C++ managers (ClubFinderMgr, ClubStreamHistoryMgr, GuildRenameMgr,
-- Guild.cpp) are NOT ported; see docs/evidence/tp360/EVIDENCE.md.
-- ============================================================================

-- ============================================================================
-- CHARACTER DATABASE TABLES - Perks Program
-- ============================================================================

CREATE TABLE IF NOT EXISTS `character_perks_currency` (
  `guid` BIGINT UNSIGNED NOT NULL COMMENT 'Character GUID',
  `currency` INT NOT NULL DEFAULT '0' COMMENT 'Current Traders Tender balance',
  `total_earned` INT NOT NULL DEFAULT '0' COMMENT 'Total Tender ever earned',
  `purchased_count` INT NOT NULL DEFAULT '0' COMMENT 'Total items purchased',
  PRIMARY KEY (`guid`)
) ENGINE=INNODB DEFAULT CHARSET=utf8mb4 COMMENT='Perks Program player currency';

-- Player purchase history
CREATE TABLE IF NOT EXISTS `character_perks_purchases` (
  `id` BIGINT UNSIGNED NOT NULL AUTO_INCREMENT COMMENT 'Primary key',
  `guid` BIGINT UNSIGNED NOT NULL COMMENT 'Character GUID',
  `vendor_item_id` INT NOT NULL COMMENT 'Purchased VendorItemID',
  `purchase_time` INT UNSIGNED NOT NULL COMMENT 'Unix timestamp of purchase',
  `refundable` TINYINT UNSIGNED NOT NULL DEFAULT '1' COMMENT '1 = can still be refunded',
  PRIMARY KEY (`id`),
  KEY `idx_guid` (`guid`),
  KEY `idx_guid_vendor` (`guid`, `vendor_item_id`)
) ENGINE=INNODB DEFAULT CHARSET=utf8mb4 COMMENT='Perks Program purchase history';

CREATE TABLE IF NOT EXISTS `character_perks_frozen` (
  `guid` BIGINT UNSIGNED NOT NULL COMMENT 'Character GUID',
  `vendor_item_id` INT NOT NULL COMMENT 'Frozen VendorItemID',
  PRIMARY KEY (`guid`)
) ENGINE=INNODB DEFAULT CHARSET=utf8mb4 COMMENT='Perks Program frozen vendor item per character';


CREATE TABLE IF NOT EXISTS `character_perks_completed_milestones` (
  `guid`           BIGINT UNSIGNED NOT NULL COMMENT 'Character GUID',
  `activity_id`    INT NOT NULL COMMENT 'PerksActivity ID (from rotation-specific XInterval)',
  `completed_time` INT UNSIGNED NOT NULL COMMENT 'Unix timestamp when completed',
  PRIMARY KEY (`guid`, `activity_id`)
) ENGINE=INNODB DEFAULT CHARSET=utf8mb4
  COMMENT='Perks Program completed threshold milestone activities per player';


-- NOTE: the old simplified Club Finder tables (`club_finder_post` / `club_finder_applicant`)
-- were removed - superseded by the SocialClub schema in
-- sql/custom/characters/SocialClub/SocialClub_characters.sql.

-- ==================== SocialClub/SocialClub_characters.sql ====================
-- ============================================================================
-- SocialClub system - character database tables
-- Ported from RolePlay_Master (Club finder parts 1+2, stream history, guild rename)
--
-- Replaces the previous simplified club finder implementation:
-- `club_finder_post` / `club_finder_applicant` (incompatible schema, dropped).
-- ============================================================================

-- Guild flag field (GUILD_FLAG_RENAME etc.)
SET @tp360_guild_flags := (SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'guild' AND COLUMN_NAME = 'flags');
SET @tp360_guild_flags_sql := IF(@tp360_guild_flags = 0, 'ALTER TABLE `guild` ADD `flags` INT NOT NULL DEFAULT 0 AFTER `leaderguid`', 'DO 0');
PREPARE tp360_guild_stmt FROM @tp360_guild_flags_sql;
EXECUTE tp360_guild_stmt;
DEALLOCATE PREPARE tp360_guild_stmt;

-- ---------------------------------------------------------------------------
-- Club Finder (guild recruitment)
-- ---------------------------------------------------------------------------

DROP TABLE IF EXISTS `club_finder_applicant`;
DROP TABLE IF EXISTS `club_finder_post`;
DROP TABLE IF EXISTS `club_finder_application`;
DROP TABLE IF EXISTS `club_finder_posting`;

CREATE TABLE `club_finder_posting` (
    `postingId`           INT UNSIGNED    NOT NULL,
    `clubId`              BIGINT UNSIGNED NOT NULL DEFAULT 0,
    `name`                VARCHAR(96)     NOT NULL DEFAULT '',
    `description`         TEXT            NULL,
    `recruitingSpecs`     BIGINT UNSIGNED NOT NULL DEFAULT 0,
    `recruitmentFlags`    INT UNSIGNED    NOT NULL DEFAULT 0,
    `itemLevelRequirement` INT UNSIGNED   NOT NULL DEFAULT 0,
    `avatarId`            INT UNSIGNED    NOT NULL DEFAULT 0,
    `displayFlags`        INT UNSIGNED    NOT NULL DEFAULT 0,
    `type`                TINYINT UNSIGNED NOT NULL DEFAULT 1,
    `crossFaction`        TINYINT UNSIGNED NOT NULL DEFAULT 0,
    `lastPosterGuid`      BIGINT UNSIGNED NOT NULL DEFAULT 0,
    `lastUpdatedTime`     BIGINT          NOT NULL DEFAULT 0,
    PRIMARY KEY (`postingId`),
    UNIQUE KEY `idx_clubId` (`clubId`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE `club_finder_application` (
    `postingId`         INT UNSIGNED    NOT NULL,
    `playerGuid`        BIGINT UNSIGNED NOT NULL,
    `comment`           TEXT            NULL,
    `specs`             BIGINT UNSIGNED NOT NULL DEFAULT 0,
    `status`            TINYINT UNSIGNED NOT NULL DEFAULT 1 COMMENT 'PlayerClubRequestStatus: 1=Pending, 2=AutoApproved, 3=Declined, 4=Approved, 5=Joined, 6=JoinedAnother, 7=Canceled',
    `lastUpdatedTime`   BIGINT          NOT NULL DEFAULT 0,
    PRIMARY KEY (`postingId`, `playerGuid`),
    KEY `idx_playerGuid` (`playerGuid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- ---------------------------------------------------------------------------
-- Guild rename history (paid rename + refund bookkeeping)
-- ---------------------------------------------------------------------------

DROP TABLE IF EXISTS `guild_rename`;
CREATE TABLE `guild_rename` (
  `guildid` bigint unsigned NOT NULL DEFAULT '0',
  `previousName` varchar(24) CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT '',
  `costPaid` bigint unsigned NOT NULL DEFAULT '0',
  `renameTime` bigint unsigned NOT NULL DEFAULT '0',
  `refunded` tinyint unsigned NOT NULL DEFAULT '0',
  PRIMARY KEY (`guildid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='Guild Rename History';

-- ---------------------------------------------------------------------------
-- Club stream history (guild chat scrollback, read markers, mentions)
-- ---------------------------------------------------------------------------

DROP TABLE IF EXISTS `club_message`;
DROP TABLE IF EXISTS `club_stream_view_marker`;
DROP TABLE IF EXISTS `club_mention_view_marker`;
DROP TABLE IF EXISTS `club_member_mention`;

CREATE TABLE `club_message` (
    `clubId`           BIGINT UNSIGNED NOT NULL,
    `streamId`         BIGINT UNSIGNED NOT NULL,
    `epoch`            BIGINT UNSIGNED NOT NULL COMMENT 'MessageId.epoch - microseconds since unix epoch',
    `position`         BIGINT UNSIGNED NOT NULL COMMENT 'MessageId.position - monotonic per (club, stream)',
    `authorAccountId`  INT UNSIGNED    NOT NULL DEFAULT 0,
    `authorGuid`       BIGINT UNSIGNED NOT NULL,
    `content`          TEXT            NOT NULL,
    `createdTime`      BIGINT UNSIGNED NOT NULL DEFAULT 0 COMMENT 'unix seconds, for age based retention',
    PRIMARY KEY (`clubId`, `streamId`, `epoch`, `position`),
    KEY `idx_createdTime` (`createdTime`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE `club_stream_view_marker` (
    `clubId`       BIGINT UNSIGNED NOT NULL,
    `streamId`     BIGINT UNSIGNED NOT NULL,
    `memberGuid`   BIGINT UNSIGNED NOT NULL,
    `lastViewTime` BIGINT UNSIGNED NOT NULL DEFAULT 0 COMMENT 'microseconds since unix epoch',
    PRIMARY KEY (`clubId`, `streamId`, `memberGuid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE `club_mention_view_marker` (
    `memberGuid`   BIGINT UNSIGNED NOT NULL,
    `lastViewTime` BIGINT UNSIGNED NOT NULL DEFAULT 0 COMMENT 'microseconds since unix epoch',
    PRIMARY KEY (`memberGuid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE `club_member_mention` (
    `clubId`          BIGINT UNSIGNED NOT NULL,
    `streamId`        BIGINT UNSIGNED NOT NULL,
    `memberGuid`      BIGINT UNSIGNED NOT NULL COMMENT 'the mentioned member',
    `epoch`           BIGINT UNSIGNED NOT NULL,
    `position`        BIGINT UNSIGNED NOT NULL,
    `authorGuid`      BIGINT UNSIGNED NOT NULL,
    `authorAccountId` INT UNSIGNED    NOT NULL DEFAULT 0,
    `createdTime`     BIGINT UNSIGNED NOT NULL DEFAULT 0,
    PRIMARY KEY (`memberGuid`, `epoch`, `position`),
    KEY `idx_createdTime` (`createdTime`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
