-- Funeral offerings (Stone Sculpture, Ornamented Shield, Decorated Teapot, Handcrafted Boat): each chest is personal loot,
-- so every player loots its own offering, and a player's first opening of a chest casts the offering kill-credit spell
-- (the chest's spell runs once per user until the chest's loot is cleared).

-- The shared chest loot is cleared so the personal loot id is the one used; the chest spell is the offering credit.
UPDATE `gameobject_template` SET `Data1`=0, `Data26`=375382, `AIName`='', `ScriptName`='' WHERE `entry` IN (377472,377475,377477,377478);

DELETE FROM `gameobject_loot_template` WHERE `Entry` IN (377472,377475,377477,377478,111683,111687,111688,111689);
INSERT INTO `gameobject_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES
(111683,0,194115,100,1,1,0,1,1,'Stone Sculpture'),
(111687,0,194119,100,1,1,0,1,1,'Ornamented Shield'),
(111688,0,194120,100,1,1,0,1,1,'Decorated Teapot'),
(111689,0,194121,100,1,1,0,1,1,'Handcrafted Boat');

DELETE FROM `smart_scripts` WHERE `entryorguid` IN (377472,377475,377477,377478) AND `source_type`=1;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry` IN (377472,377475,377477,377478) AND `SourceId`=1;
