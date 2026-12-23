-- Funeral offerings (Stone Sculpture, Ornamented Shield, Decorated Teapot, Handcrafted Boat): each chest is personal loot,
-- so every player loots its own offering, and a player's first opening of a chest casts the offering kill-credit spell
-- (the chest's spell runs once per user until the chest's loot is cleared).
-- The shared chest loot is cleared so the personal loot id is the one used; the chest spell is the offering credit.

DELETE FROM `gameobject_loot_template` WHERE `Entry` IN (111683, 111687, 111688, 111689);
INSERT INTO `gameobject_loot_template` (`Entry`, `ItemType`, `Item`, `QuestRequired`, `Comment`) VALUES
(111683, 0, 194115, 1, 'Stone Sculpture'),
(111687, 0, 194119, 1, 'Ornamented Shield'),
(111688, 0, 194120, 1, 'Decorated Teapot'),
(111689, 0, 194121, 1, 'Handcrafted Boat');

UPDATE `gameobject_template` SET `Data2`=30, `Data26`=375382 WHERE `entry` IN (377472, 377475, 377477, 377478);
