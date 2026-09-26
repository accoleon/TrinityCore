--
-- Chromie Time (Timewalking Campaigns): the timeline a character has selected.
--
-- The value is a UIChromieTimeExpansionInfo record id (NOT an Expansions enum value);
-- 0 means "no timeline" (the present). Client build 69875 ships 9 records, as the store
-- reports them (`.chromietime list`):
--
--   id  mask   era
--    5  0x09   Cataclysm (includes the Classic bit)
--    6  0x02   The Burning Crusade
--    7  0x04   Wrath of the Lich King
--    8  0x10   Mists of Pandaria
--    9  0x20   Warlords of Draenor
--   10  0x40   Legion
--   14  0x100  Shadowlands
--   15  0x80   Battle for Azeroth
--   16  0x200  Dragonflight
--
-- (Do not read these ids out of data/dbc/.../UIChromieTimeExpansionInfo.db2 with an ad-hoc
-- WDC5 reader: the file carries no ID column, so the loader takes it from the file's own id
-- table and a naive reader reports different numbers. A wrong id is rejected where it is
-- used - conditions with "has non existing UiChromieTimeExpansionInfo id in value1" in
-- logs/worldserver/DBErrors.log, a command with "is not a Chromie Time timeline".)
--
-- smallint, not tinyint: this client's record ids run into the thousands.
--
-- The ALTER is guarded so the file is safe to *re-apply* - the auto-updater re-applies any
-- update whose content hash changed, and a bare ADD COLUMN then fails with "Duplicate
-- column name" and takes the whole worldserver down with it.
--
SET @haveColumn := (SELECT COUNT(*) FROM `information_schema`.`COLUMNS`
  WHERE `TABLE_SCHEMA` = DATABASE() AND `TABLE_NAME` = 'characters' AND `COLUMN_NAME` = 'chromieTimeExpansionId');
SET @stmt := IF(@haveColumn = 0,
  'ALTER TABLE `characters` ADD COLUMN `chromieTimeExpansionId` smallint unsigned NOT NULL DEFAULT ''0'' AFTER `transmogOutfitLocked`',
  'SELECT 1');
PREPARE chromieTimeAlter FROM @stmt;
EXECUTE chromieTimeAlter;
DEALLOCATE PREPARE chromieTimeAlter;

-- The mask's bits are Expansions enum values; CTROptions::ChromieTimeExpansionMask is filled
-- from the record's mask on login (it also filters the random dungeon pool) and the low bit of
-- ConditionalFlags[0] marks the character as "in Chromie Time" for content tuning.
--
