-- Sweetsuckle (376299) is a chest whose personal loot (Data30 110445) had no gameobject_loot_template row:
-- the click gave nothing. The row gives the quest's bloom while the quest needs it.
-- Incense Burner (380938, a spellcaster whose spell 386437 makes its user cast 377805, the kill credit of
-- 191602) had no spawn. One stands at the guide's burn point inside Ohn Seshteng's building.

DELETE FROM `gameobject` WHERE `guid`=99470218;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99470218, 380938, 2444, -280.645, 2062.24, 453.37, 1, 120, 255, 1);

DELETE FROM `gameobject_loot_template` WHERE `Entry`=110445;
INSERT INTO `gameobject_loot_template` (`Entry`, `ItemType`, `Item`, `QuestRequired`, `Comment`) VALUES
(110445, 0, 191160, 1, 'Sweetsuckle Bloom');
