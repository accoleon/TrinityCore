-- Ohn'ahran Plains quest-item loot sources (LoreWalker rows, matched against the client's
-- creature_questitem / gameobject_questitem lists and the item names).
-- Connection to Ohn'ahra (65805): Salamanther Heart, Fowl Tailfeathers, River Reeds.
-- Mud Snapper: Perfectly Tender Turtle Meat (65900).
-- Flyspawn Beetle: Flyspawn Beetle Parts (70062).

DELETE FROM `creature_loot_template` WHERE `Entry` IN (186456, 193996);
DELETE FROM `creature_loot_template` WHERE `ItemType`=0 AND (`Entry`, `Item`) IN ((186308, 191085), (190708, 191102), (190961, 191103));
INSERT INTO `creature_loot_template` (`Entry`, `ItemType`, `Item`, `QuestRequired`, `MaxCount`, `Comment`) VALUES
(186308, 0, 191085, 1, 1, 'Mud Snapper - Perfectly Tender Turtle Meat'),
(186456, 0, 198460, 1, 1, 'Flyspawn Beetle - Flyspawn Beetle Parts'),
(190708, 0, 191102, 1, 3, 'Jadethroat Mallard - Fowl Tailfeathers'),
(190961, 0, 191103, 1, 1, 'Mudwalker Salamanther - Salamanther Heart'),
(193996, 0, 198460, 1, 1, 'Flyspawn Beetle - Flyspawn Beetle Parts');

DELETE FROM `creature_template_difficulty` WHERE `Entry` IN (186456, 193996);
INSERT INTO `creature_template_difficulty` (`Entry`, `DifficultyID`, `ContentTuningID`, `HealthScalingExpansion`, `HealthModifier`, `CreatureDifficultyID`, `TypeFlags`, `LootID`, `VerifiedBuild`) VALUES
(186456, 0, 2439, 9, 0.3, 210777, 1, 186456, 46658),
(186456, 1, 2439, 9, 0.3, 210777, 1, 186456, 46924),
(193996, 0, 2253, 9, 0.3, 222225, 1, 193996, 46658),
(193996, 1, 2253, 9, 0.3, 222225, 1, 193996, 47187);

DELETE FROM `gameobject_loot_template` WHERE `Entry`=376152;
INSERT INTO `gameobject_loot_template` (`Entry`, `ItemType`, `Item`, `QuestRequired`, `Comment`) VALUES
(376152, 0, 191101, 1, 'River Reeds - River Reeds');

UPDATE `gameobject_template` SET `Data1`=376152 WHERE `entry`=376152;
