-- Item 515: secondary power (Essence for an Evoker) and absolute primary power in fight events.
ALTER TABLE `bot_fight_event`
  ADD COLUMN `power_cur` int unsigned NOT NULL DEFAULT 0 AFTER `power_pct`,
  ADD COLUMN `power_max` int unsigned NOT NULL DEFAULT 0 AFTER `power_cur`,
  ADD COLUMN `power2_type` tinyint NOT NULL DEFAULT -1 AFTER `power_max`,
  ADD COLUMN `power2_cur` smallint unsigned NOT NULL DEFAULT 0 AFTER `power2_type`,
  ADD COLUMN `power2_max` smallint unsigned NOT NULL DEFAULT 0 AFTER `power2_cur`;
