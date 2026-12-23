-- Prey: Anguish from Beyond (96528) gives 35 Coffer Key Shards (video: reward window and chat).
UPDATE `quest_template` SET `RewardCurrencyID1` = 3310, `RewardCurrencyQty1` = 35 WHERE `ID` = 96528;

-- The Nebulous Voidcore roll after a hunt. The Voidcore's text names Nightmare hunts alone. Roll, currency and cost are a row of
-- BonusRoll.db2, whose item is Nebulous Voidcache: Prey (280131); the equipment has the Great Vault's item level, Hero 1/6.
DROP TABLE IF EXISTS `prey_reward_bonus_roll`;
CREATE TABLE `prey_reward_bonus_roll` (
  `Difficulty` tinyint unsigned NOT NULL,
  `BonusRollID` int unsigned NOT NULL COMMENT 'BonusRoll.db2',
  `CurrencyID` int unsigned NOT NULL,
  `Cost` int unsigned NOT NULL,
  `BonusListID` int NOT NULL COMMENT 'rank 1 of the upgrade track of the piece of equipment',
  `ItemLevel` int unsigned NOT NULL COMMENT 'the item level that rank gives',
  `Comment` varchar(255) NOT NULL DEFAULT '',
  PRIMARY KEY (`Difficulty`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
INSERT INTO `prey_reward_bonus_roll` VALUES
(3, 262, 3418, 1, 12841, 305, 'Nightmare, Hero 1/6');

-- Preyhunter's Hero Chest: the list of rewards is that of Nebulous Voidcache: Prey (both item texts), gold from Wowhead's
-- average of 180 gold. That the list is the one of the other Preyhunter's chests is an estimate, and so are the supplies and
-- materials, which are the Champion chest's.
DELETE FROM `prey_reward_container` WHERE `ItemID` = 279574;
INSERT INTO `prey_reward_container` VALUES (279574, 12841, 305, 0, 0, 'Hero 1/6');
DELETE FROM `item_template_addon` WHERE `Id` = 279574;
INSERT INTO `item_template_addon` (`Id`, `MinMoneyLoot`, `MaxMoneyLoot`) VALUES (279574, 1800000, 1800000);
DELETE FROM `item_loot_template` WHERE `Entry` = 279574;
INSERT INTO `item_loot_template` (`Entry`, `ItemType`, `Item`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`, `Comment`)
SELECT 279574, `ItemType`, `Item`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`, `Comment` FROM `item_loot_template` WHERE `Entry` = 275726;

-- The loot of the souls' own spells 1306917 (Afflicted Soul) and 1306918 (Tormented Soul), by the effects' MiscValue
DELETE FROM `spell_loot_template` WHERE `Entry` IN (142769, 142772);
INSERT INTO `spell_loot_template` (`Entry`, `ItemType`, `Item`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`, `Comment`) VALUES
(142769, 0, 275726, 100, 0, 1, 0, 1, 1, 'Afflicted Soul - Preyhunter''s Champion Chest'),
(142772, 0, 279574, 100, 0, 1, 0, 1, 1, 'Tormented Soul - Preyhunter''s Hero Chest');
DELETE FROM `spell_script_names` WHERE `spell_id` IN (1306913, 1306916);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES (1306913, 'spell_prey_soul'), (1306916, 'spell_prey_soul');
