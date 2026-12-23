-- Trading Post / Delves hotfix DB2-override tables
-- Ported from third-party-cores/stefalwow (DoomcoreCustom fork), sql/custom/hotfixes:
-- SocialClub/SocialClub_hotfixes.sql
-- Delves/DelvesTables_hotfixes.sql
-- These tables are the fork's DB2 override sources. This core ships the DB2
-- metadata for most of them (ChatProfanity, GuildTabard*, DelvesSeason,
-- PlayerCompanionInfo, PerksVendor*, PerksActivity*) but only registers a
-- hotfix SELECT for perks_activity/perks_activity_locale, so the rest are inert
-- data tables here until the fork's DB2 loaders are ported (see evidence file).
-- All statements are idempotent (DROP + CREATE IF NOT EXISTS, DELETE + INSERT).
-- SocialClub system - hotfixes database tables
-- Ported from RolePlay_Master (Club finder part 1)
-- These tables are OVERRIDE sources for DB2Storage: the base rows load from the
-- client db2 files (ChatProfanity.db2, GuildTabard*.db2); rows here only need to
-- exist for server-side custom records. Structure matches retail dumps.
-- Table structure for table `chat_profanity`
-- Table structure for table `chat_profanity_locale`
-- Table structure for table `guild_tabard_emblem`
-- Table structure for table `guild_tabard_background`
-- Table structure for table `guild_tabard_border`
-- ==================== Delves/DelvesTables_hotfixes.sql ====================
-- HOTFIX DATABASE TABLES - Perks and Delves (DB2 Overrides)
-- Delves Season
-- Season 4 = Midnight S1 (Delver's of the Deep)
-- Delves Season X Spell
-- Player Companion Info
-- Player Companion Info Locale
-- Perks Activity Condition
-- Perks Activity Tag
-- Perks Activity Tag Locale
-- Perks Activity X Holidays
-- Perks Activity X Tag
-- Perks UI Theme
-- Perks Vendor Category
-- Perks Vendor Category Locale
-- Perks Vendor Item (DB2)
-- Perks Vendor Item UI Group
-- Perks Vendor Item UI Group Locale
-- Perks Vendor Item UI Info
-- Perks Vendor Item X Interval
-- Perks Activity Threshold
-- Perks Activity Threshold Group
-- Perks Activity Threshold Group Locale
-- Perks Activity X Interval

DELETE FROM `delves_season` WHERE `ID` IN (1, 2, 3, 4);
INSERT INTO `delves_season` (`ID`, `FactionID`, `VerifiedBuild`) VALUES
(1, 2644, 66527),
(2, 2683, 66527),
(3, 2722, 66527),
(4, 2742, 66527);

DELETE FROM `player_companion_info` WHERE `ID` IN (1, 9, 10, 11, 12);
INSERT INTO `player_companion_info` (`ID`, `DelvesSeasonID`, `TraitTreeID`, `TraitNodeID_DPS`, `TraitNodeID_Heal`, `TraitSubTreeID_DPS`, `TraitSubTreeID_Heal`, `TraitSubTreeID_Tank`, `FactionID`, `CreatureDisplayInfoID`, `UiModelSceneID`, `Field_011`, `Field_012`, `FlavorNodeID`, `Field_014`, `UnlockDescription`, `Field_001`, `VerifiedBuild`) VALUES
(1, 1, 874, 99855, 99854, 29, 30, 81, 2640, 115505, 898, 395, 0, 0, 1, 'Unlocks with the quest "Delve into the Earth" in the Isle of Dorn campaign.', NULL, 66527),
(9, 2, 1060, 104031, 104036, 84, 83, 82, 2640, 115505, 898, 395, 0, 0, 1, 'Unlocks with the quest "Delve into the Earth" in the Isle of Dorn campaign.', NULL, 66527),
(10, 3, 1151, 107570, 107571, 100, 98, 99, 2640, 115505, 898, 395, 1, 0, 1, 'Unlocks with the quest "Delve into the Earth" in the Isle of Dorn campaign.', NULL, 66527),
(11, 4, 1168, 109951, 109950, 108, 109, 110, 2744, 67214, 1135, 396, 1, 0, 2, 'Unlocks with the quest "Void Walk With Me" in the Eversong Woods campaign.', NULL, 66527),
(12, 5, 1223, 110786, 110785, 141, 142, 140, 2744, 67214, 1135, 396, 1, 110784, 2, 'Unlocks with the quest "Void Walk With Me" in the Eversong Woods campaign.', 'Poisons', 66527);
