-- A quest chest whose loot id is only its personal loot id (gameobject_template chestPersonalLoot, chestLoot 0)
-- needs gameobject_loot_template rows under that id, or it opens with empty loot.

DELETE FROM `gameobject_loot_template` WHERE `Entry` IN (111235, 121589);
INSERT INTO `gameobject_loot_template` (`Entry`, `ItemType`, `Item`, `QuestRequired`) VALUES
(111235, 0, 192768, 1),
(121589, 0, 213157, 1);
