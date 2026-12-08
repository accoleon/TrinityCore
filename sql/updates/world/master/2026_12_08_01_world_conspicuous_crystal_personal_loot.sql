-- Conspicuous Crystal: each crystal is personal loot, so every player on the quest takes its own quest item from
-- each spawn instead of the first opener emptying the crystal for everyone until it respawns.

-- The shared chest loot is cleared so the template's personal loot id is the one used.
UPDATE `gameobject_template` SET `Data1`=0 WHERE `entry`=376335;

DELETE FROM `gameobject_loot_template` WHERE `Entry` IN (376335,110857);
INSERT INTO `gameobject_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES
(110857,0,192203,100,1,1,0,1,1,'Conspicuous Crystal');
