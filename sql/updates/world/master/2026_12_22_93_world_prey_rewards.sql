-- The rewards of a Prey hunt's turn-in (PreyRewardMgr). Difficulty is 1 Normal, 2 Hard, 3 Nightmare.
DROP TABLE IF EXISTS `prey_reward_difficulty`, `prey_reward_currency`, `prey_reward_journey`, `prey_reward_hunt`, `prey_reward_container`, `prey_reward_equipment`;

CREATE TABLE `prey_reward_difficulty` (
  `Difficulty` tinyint unsigned NOT NULL,
  `ChestItemID` int unsigned NOT NULL COMMENT 'the first WeeklyChests hunts of the week',
  `SackItemID` int unsigned NOT NULL COMMENT 'the hunts after them',
  `WeeklyChests` int unsigned NOT NULL,
  `VaultSource` tinyint unsigned NOT NULL COMMENT 'weekly_reward_season_activity_tier.Source',
  `VaultLevel` int NOT NULL COMMENT 'MythicPlusSeasonRewardLevels level',
  `Comment` varchar(255) NOT NULL DEFAULT '',
  PRIMARY KEY (`Difficulty`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- The containers are the Season 2 Preyhunter's items of ItemSparse.db2; the vault levels are the one row of each activity tier.
INSERT INTO `prey_reward_difficulty` VALUES
(1, 275918, 275919, 2, 2, 1, 'Preyhunter''s Adventurer Chest / Sack, vault 279'),
(2, 275822, 275917, 2, 3, 5, 'Preyhunter''s Veteran Chest / Sack, vault 292'),
(3, 275726, 275728, 2, 4, 8, 'Preyhunter''s Champion Chest / Sack, vault 305');

CREATE TABLE `prey_reward_currency` (
  `Difficulty` tinyint unsigned NOT NULL,
  `CurrencyID` int unsigned NOT NULL,
  `Amount` int unsigned NOT NULL,
  `Comment` varchar(255) NOT NULL DEFAULT '',
  PRIMARY KEY (`Difficulty`,`CurrencyID`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- The Mistcrests are the guide's. No source gives the Coffer Key Shard and Remnant of Anguish amounts: estimates.
INSERT INTO `prey_reward_currency` VALUES
(1, 3442, 10, 'Adventurer Mistcrest'),
(2, 3443, 10, 'Veteran Mistcrest'),
(3, 3444, 10, 'Champion Mistcrest'),
(3, 3445, 5, 'Hero Mistcrest'),
(1, 3310, 25, 'Coffer Key Shards (estimate)'),
(2, 3310, 35, 'Coffer Key Shards (estimate)'),
(3, 3310, 50, 'Coffer Key Shards (estimate)'),
(1, 3392, 50, 'Remnant of Anguish (estimate)'),
(2, 3392, 75, 'Remnant of Anguish (estimate)'),
(3, 3392, 100, 'Remnant of Anguish (estimate)');

-- Preyseeker's Journey by the number of the hunt in the week, all difficulties together: the last row whose FromHunt is
-- reached. CurrencyTypes.db2 has the name twice: 3387 fills faction 2764 (Prey: Season 1), 3515 faction 2808
-- (Preyhunter's Journey, renown currency 3514, 10 ranks of 4000).
CREATE TABLE `prey_reward_journey` (
  `FromHunt` int unsigned NOT NULL,
  `CurrencyID` int unsigned NOT NULL,
  `Amount` int unsigned NOT NULL,
  PRIMARY KEY (`FromHunt`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
INSERT INTO `prey_reward_journey` VALUES (1, 3515, 5000), (2, 3515, 1000), (5, 3515, 50);

-- The hunt quests: the thirty targets carry one treasure picker per difficulty. 97124-97127 (Targets 31-34) are titled
-- Hard and carry pickers 4876 and 4878 of the Nightmare quests; the title decides.
CREATE TABLE `prey_reward_hunt` (
  `QuestID` int unsigned NOT NULL,
  `Difficulty` tinyint unsigned NOT NULL,
  PRIMARY KEY (`QuestID`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
INSERT INTO `prey_reward_hunt`
SELECT `QuestID`, MIN(CASE `TreasurePickerID` WHEN 4269 THEN 1 WHEN 4270 THEN 2 ELSE 3 END)
FROM `quest_treasure_pickers` WHERE `TreasurePickerID` IN (4269, 4270, 4271) GROUP BY `QuestID`;
INSERT INTO `prey_reward_hunt` VALUES (97124, 2), (97125, 2), (97126, 2), (97127, 2);

CREATE TABLE `prey_reward_container` (
  `ItemID` int unsigned NOT NULL,
  `BonusListID` int NOT NULL COMMENT 'rank 1 of the upgrade track of the piece of equipment, 0 for none',
  `ItemLevel` int unsigned NOT NULL COMMENT 'the item level that rank gives',
  `WeeklyItemID` int unsigned NOT NULL COMMENT 'can be in the first four containers of the week',
  `WeeklyItemChance` float NOT NULL,
  `Comment` varchar(255) NOT NULL DEFAULT '',
  PRIMARY KEY (`ItemID`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- ItemBonusListGroupEntry.db2 groups 614, 615, 616: the Season 2 Adventurer, Veteran and Champion tracks.
-- The item text gives "a chance to include Corrosive Souls" in the week's first four containers; 50% is an estimate.
INSERT INTO `prey_reward_container` VALUES
(275918, 12817, 266, 273000, 50, 'Adventurer 1/6'),
(275822, 12825, 279, 273000, 50, 'Veteran 1/6'),
(275726, 12833, 292, 273000, 50, 'Champion 1/6'),
(275919, 0, 0, 273000, 50, 'sack'),
(275917, 0, 0, 273000, 50, 'sack'),
(275728, 0, 0, 273000, 50, 'sack');

-- The chests' equipment: the Preyhunter's set of ItemSparse.db2 and the Quel'Thalas world quest trinkets of its
-- chests' lists in AllTheThings that take an upgrade track.
CREATE TABLE `prey_reward_equipment` (
  `ItemID` int unsigned NOT NULL,
  PRIMARY KEY (`ItemID`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
INSERT INTO `prey_reward_equipment` VALUES
(275488), (275489), (275490), (275491), (275492), (275493), (275494), (275495), (275496), (275497), (275498), (275499),
(275500), (275501), (275502), (275503), (275504), (275505), (275506), (275507), (275508), (275509), (275510), (275511),
(275512), (275513), (275514), (275515), (275516), (275517), (275518), (275519), (275522), (275523), (275524), (275525),
(275526), (275527), (275528), (275529), (275530), (275531), (275532), (275533), (275534), (275535), (275536), (275537),
(275538), (275539), (275540), (275541), (275542), (275543), (275544), (275545), (275546), (275547), (275548), (274493),
(274494), (274495), (274496), (274497), (274498), (274499), (280047), (280091), (280123), (251782), (251783), (251784),
(251786), (251788), (251791), (264694), (264701);

-- Gold: a retail Champion chest gave 175 gold; the Preyseeker's Coin Pouches 269005-269007 hold 125, 150 and 175 gold for
-- the three difficulties. The sacks' item text names the same contents without the equipment: the same gold.
DELETE FROM `item_template_addon` WHERE `Id` IN (275918, 275919, 275822, 275917, 275726, 275728);
INSERT INTO `item_template_addon` (`Id`, `MinMoneyLoot`, `MaxMoneyLoot`) VALUES
(275918, 1250000, 1250000), (275919, 1250000, 1250000),
(275822, 1500000, 1500000), (275917, 1500000, 1500000),
(275726, 1750000, 1750000), (275728, 1750000, 1750000);

-- Supplies: a retail Champion chest gave 160 Voidlight Marl (3316); the other two amounts are estimates. The profession
-- materials (one of six, at 50% in a chest and always in a sack) are estimates.
DELETE FROM `item_loot_template` WHERE `Entry` IN (275918, 275919, 275822, 275917, 275726, 275728);
INSERT INTO `item_loot_template` (`Entry`, `ItemType`, `Item`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`, `Comment`) VALUES
(275918, 1, 3316, 100, 0, 1, 0, 120, 120, 'Voidlight Marl'),
(275918, 0, 236761, 8.33, 0, 1, 1, 3, 6, 'Tranquility Bloom'),
(275918, 0, 237359, 8.33, 0, 1, 1, 3, 6, 'Refulgent Copper Ore'),
(275918, 0, 238511, 8.33, 0, 1, 1, 3, 6, 'Void-Tempered Leather'),
(275918, 0, 236963, 8.33, 0, 1, 1, 3, 6, 'Bright Linen'),
(275918, 0, 243599, 8.33, 0, 1, 1, 3, 6, 'Eversinging Dust'),
(275918, 0, 236949, 8.33, 0, 1, 1, 3, 6, 'Mote of Light'),
(275919, 1, 3316, 100, 0, 1, 0, 120, 120, 'Voidlight Marl'),
(275919, 0, 236761, 16.67, 0, 1, 1, 3, 6, 'Tranquility Bloom'),
(275919, 0, 237359, 16.67, 0, 1, 1, 3, 6, 'Refulgent Copper Ore'),
(275919, 0, 238511, 16.67, 0, 1, 1, 3, 6, 'Void-Tempered Leather'),
(275919, 0, 236963, 16.67, 0, 1, 1, 3, 6, 'Bright Linen'),
(275919, 0, 243599, 16.67, 0, 1, 1, 3, 6, 'Eversinging Dust'),
(275919, 0, 236949, 16.67, 0, 1, 1, 3, 6, 'Mote of Light'),
(275822, 1, 3316, 100, 0, 1, 0, 140, 140, 'Voidlight Marl'),
(275822, 0, 236761, 8.33, 0, 1, 1, 4, 8, 'Tranquility Bloom'),
(275822, 0, 237359, 8.33, 0, 1, 1, 4, 8, 'Refulgent Copper Ore'),
(275822, 0, 238511, 8.33, 0, 1, 1, 4, 8, 'Void-Tempered Leather'),
(275822, 0, 236963, 8.33, 0, 1, 1, 4, 8, 'Bright Linen'),
(275822, 0, 243599, 8.33, 0, 1, 1, 4, 8, 'Eversinging Dust'),
(275822, 0, 236949, 8.33, 0, 1, 1, 4, 8, 'Mote of Light'),
(275917, 1, 3316, 100, 0, 1, 0, 140, 140, 'Voidlight Marl'),
(275917, 0, 236761, 16.67, 0, 1, 1, 4, 8, 'Tranquility Bloom'),
(275917, 0, 237359, 16.67, 0, 1, 1, 4, 8, 'Refulgent Copper Ore'),
(275917, 0, 238511, 16.67, 0, 1, 1, 4, 8, 'Void-Tempered Leather'),
(275917, 0, 236963, 16.67, 0, 1, 1, 4, 8, 'Bright Linen'),
(275917, 0, 243599, 16.67, 0, 1, 1, 4, 8, 'Eversinging Dust'),
(275917, 0, 236949, 16.67, 0, 1, 1, 4, 8, 'Mote of Light'),
(275726, 1, 3316, 100, 0, 1, 0, 160, 160, 'Voidlight Marl'),
(275726, 0, 236761, 8.33, 0, 1, 1, 5, 10, 'Tranquility Bloom'),
(275726, 0, 237359, 8.33, 0, 1, 1, 5, 10, 'Refulgent Copper Ore'),
(275726, 0, 238511, 8.33, 0, 1, 1, 5, 10, 'Void-Tempered Leather'),
(275726, 0, 236963, 8.33, 0, 1, 1, 5, 10, 'Bright Linen'),
(275726, 0, 243599, 8.33, 0, 1, 1, 5, 10, 'Eversinging Dust'),
(275726, 0, 236949, 8.33, 0, 1, 1, 5, 10, 'Mote of Light'),
(275728, 1, 3316, 100, 0, 1, 0, 160, 160, 'Voidlight Marl'),
(275728, 0, 236761, 16.67, 0, 1, 1, 5, 10, 'Tranquility Bloom'),
(275728, 0, 237359, 16.67, 0, 1, 1, 5, 10, 'Refulgent Copper Ore'),
(275728, 0, 238511, 16.67, 0, 1, 1, 5, 10, 'Void-Tempered Leather'),
(275728, 0, 236963, 16.67, 0, 1, 1, 5, 10, 'Bright Linen'),
(275728, 0, 243599, 16.67, 0, 1, 1, 5, 10, 'Eversinging Dust'),
(275728, 0, 236949, 16.67, 0, 1, 1, 5, 10, 'Mote of Light');
