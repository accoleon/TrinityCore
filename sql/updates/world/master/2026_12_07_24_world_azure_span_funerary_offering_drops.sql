-- Quest-required item drop from the gnolls and hyenas at the camp; 60% per kill.
DELETE FROM `creature_loot_template` WHERE `Entry` IN (183340, 183341, 183343, 186490) AND `ItemType` = 0 AND `Item` = 191107;
INSERT INTO `creature_loot_template` (`Entry`, `ItemType`, `Item`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`, `Comment`) VALUES
(183340, 0, 191107, 60, 1, 1, 0, 1, 1, ''),
(183341, 0, 191107, 60, 1, 1, 0, 1, 1, ''),
(183343, 0, 191107, 60, 1, 1, 0, 1, 1, ''),
(186490, 0, 191107, 60, 1, 1, 0, 1, 1, '');
