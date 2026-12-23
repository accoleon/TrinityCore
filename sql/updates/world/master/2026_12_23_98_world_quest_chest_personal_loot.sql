-- A quest chest whose loot id is only its personal loot id (gameobject_template chestPersonalLoot, chestLoot 0)
-- needs gameobject_loot_template rows under that id, or it opens with empty loot.

DELETE FROM `gameobject_loot_template` WHERE (`Entry`, `ItemType`, `Item`) IN ((121589, 0, 213157), (111235, 0, 192768));
INSERT INTO `gameobject_loot_template` (`Entry`, `ItemType`, `Item`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`) VALUES
(121589, 0, 213157, 100, 1, 1, 0, 1, 1),
(111235, 0, 192768, 100, 1, 1, 0, 1, 1);
