INSERT INTO characters.item_instance (guid, itemEntry, owner_guid, count, durability, enchantments, createTime, flags, playedTime) VALUES (855499,556,6,5,0,'0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 ',1790587414,0,0);
INSERT INTO characters.character_inventory (guid, bag, slot, item) VALUES (6,0,37,855499);
UPDATE characters.characters SET money=3000000 WHERE guid=6;
