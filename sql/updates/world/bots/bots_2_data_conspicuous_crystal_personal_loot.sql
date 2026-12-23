-- Conspicuous Crystal: each crystal is personal loot, so every player on the quest takes its own quest item from
-- each spawn instead of the first opener emptying the crystal for everyone until it respawns.
-- The shared chest loot is cleared so the template's personal loot id is the one used.

DELETE FROM `gameobject_loot_template` WHERE `Entry`=110857;
INSERT INTO `gameobject_loot_template` (`Entry`, `ItemType`, `Item`, `QuestRequired`, `Comment`) VALUES
(110857, 0, 192203, 1, 'Conspicuous Crystal');

UPDATE `gameobject_template` SET `Data2`=0 WHERE `entry`=376335;
