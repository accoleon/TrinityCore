-- Frozen Tail Darter (200220) is fished in The Azure Span (zone 13646) while a quest needs it.
-- The zone entry serves every subarea of it that has no fishing loot of its own (GameObject::GetFishLoot walks
-- the bobber's area up to its parent zone).
DELETE FROM `fishing_loot_template` WHERE `Entry` = 13646 AND `ItemType` = 0 AND `Item` = 200220;
INSERT INTO `fishing_loot_template` (`Entry`, `ItemType`, `Item`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`, `Comment`) VALUES
(13646, 0, 200220, 60, 1, 1, 0, 1, 1, 'The Azure Span - Frozen Tail Darter');
