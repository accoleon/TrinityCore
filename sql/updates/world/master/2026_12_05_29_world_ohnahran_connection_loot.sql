-- Ohn'ahran Plains quest-item loot sources (LoreWalker rows, matched against the client's
-- creature_questitem / gameobject_questitem lists and the item names).

-- Connection to Ohn'ahra (65805): Salamanther Heart, Fowl Tailfeathers, River Reeds.
DELETE FROM `creature_loot_template` WHERE (`Entry` = 190961 AND `Item` = 191103) OR (`Entry` = 190708 AND `Item` = 191102);
INSERT INTO `creature_loot_template` (`Entry`, `ItemType`, `Item`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`, `Comment`) VALUES
(190961, 0, 191103, 100, 1, 1, 0, 1, 1, 'Mudwalker Salamanther - Salamanther Heart'),
(190708, 0, 191102, 100, 1, 1, 0, 1, 3, 'Jadethroat Mallard - Fowl Tailfeathers');

UPDATE `gameobject_template` SET `Data1` = 376152 WHERE `entry` = 376152;
DELETE FROM `gameobject_loot_template` WHERE `Entry` = 376152 AND `Item` = 191101;
INSERT INTO `gameobject_loot_template` (`Entry`, `ItemType`, `Item`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`, `Comment`) VALUES
(376152, 0, 191101, 100, 1, 1, 0, 1, 1, 'River Reeds - River Reeds');

-- Mud Snapper: Perfectly Tender Turtle Meat (65900).
DELETE FROM `creature_loot_template` WHERE `Entry` = 186308 AND `Item` = 191085;
INSERT INTO `creature_loot_template` (`Entry`, `ItemType`, `Item`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`, `Comment`) VALUES
(186308, 0, 191085, 100, 1, 1, 0, 1, 1, 'Mud Snapper - Perfectly Tender Turtle Meat');

-- Flyspawn Beetle: Flyspawn Beetle Parts (70062).
UPDATE `creature_template_difficulty` SET `LootID` = `Entry` WHERE `Entry` IN (186456, 193996) AND `DifficultyID` IN (0, 1);
DELETE FROM `creature_loot_template` WHERE `Entry` IN (186456, 193996) AND `Item` = 198460;
INSERT INTO `creature_loot_template` (`Entry`, `ItemType`, `Item`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`, `Comment`) VALUES
(186456, 0, 198460, 100, 1, 1, 0, 1, 1, 'Flyspawn Beetle - Flyspawn Beetle Parts'),
(193996, 0, 198460, 100, 1, 1, 0, 1, 1, 'Flyspawn Beetle - Flyspawn Beetle Parts');
