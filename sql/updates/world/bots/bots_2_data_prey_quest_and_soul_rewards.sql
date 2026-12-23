-- Prey: Anguish from Beyond (96528) gives 35 Coffer Key Shards (video: reward window and chat).
-- The Nebulous Voidcore roll after a hunt. The Voidcore's text names Nightmare hunts alone. Roll, currency and cost are a row of
-- BonusRoll.db2, whose item is Nebulous Voidcache: Prey (280131); the equipment has the Great Vault's item level, Hero 1/6.
-- Preyhunter's Hero Chest: the list of rewards is that of Nebulous Voidcache: Prey (both item texts), gold from Wowhead's
-- average of 180 gold. That the list is the one of the other Preyhunter's chests is an estimate, and so are the supplies and
-- materials, which are the Champion chest's.
-- The loot of the souls' own spells 1306917 (Afflicted Soul) and 1306918 (Tormented Soul), by the effects' MiscValue

DELETE FROM `item_loot_template` WHERE `Entry`=279574;
INSERT INTO `item_loot_template` (`Entry`, `ItemType`, `Item`, `Chance`, `GroupId`, `MinCount`, `MaxCount`, `Comment`) VALUES
(279574, 0, 236761, 8.33, 1, 5, 10, 'Tranquility Bloom'),
(279574, 0, 236949, 8.33, 1, 5, 10, 'Mote of Light'),
(279574, 0, 236963, 8.33, 1, 5, 10, 'Bright Linen'),
(279574, 0, 237359, 8.33, 1, 5, 10, 'Refulgent Copper Ore'),
(279574, 0, 238511, 8.33, 1, 5, 10, 'Void-Tempered Leather'),
(279574, 0, 243599, 8.33, 1, 5, 10, 'Eversinging Dust'),
(279574, 2, 3316, 100, 0, 160, 160, 'Voidlight Marl');

DELETE FROM `item_template_addon` WHERE `Id`=279574;
INSERT INTO `item_template_addon` (`Id`, `MinMoneyLoot`, `MaxMoneyLoot`) VALUES
(279574, 1800000, 1800000);

DELETE FROM `prey_reward_bonus_roll` WHERE `Difficulty`=3;
INSERT INTO `prey_reward_bonus_roll` (`Difficulty`, `BonusRollID`, `CurrencyID`, `Cost`, `BonusListID`, `ItemLevel`, `Comment`) VALUES
(3, 262, 3418, 1, 12841, 305, 'Nightmare, Hero 1/6');

DELETE FROM `prey_reward_container` WHERE `ItemID`=279574;
INSERT INTO `prey_reward_container` (`ItemID`, `BonusListID`, `ItemLevel`, `WeeklyItemID`, `WeeklyItemChance`, `Comment`) VALUES
(279574, 12841, 305, 0, 0, 'Hero 1/6');

UPDATE `quest_template` SET `RewardCurrencyID1`=3310, `RewardCurrencyQty1`=35 WHERE `ID`=96528;

DELETE FROM `spell_loot_template` WHERE `Entry` IN (142769, 142772);
INSERT INTO `spell_loot_template` (`Entry`, `ItemType`, `Item`, `Comment`) VALUES
(142769, 0, 275726, 'Afflicted Soul - Preyhunter\'s Champion Chest'),
(142772, 0, 279574, 'Tormented Soul - Preyhunter\'s Hero Chest');

DELETE FROM `spell_script_names` WHERE `spell_id` IN (1306913, 1306916);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1306913, 'spell_prey_soul'),
(1306916, 'spell_prey_soul');
