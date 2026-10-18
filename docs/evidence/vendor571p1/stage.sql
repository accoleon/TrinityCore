UPDATE characters.item_instance ii JOIN characters.character_inventory ci ON ci.item=ii.guid SET ii.durability=GREATEST(1, FLOOR(ii.durability*0.2)) WHERE ci.guid=6 AND ci.bag=0 AND ci.slot<19 AND ii.durability>0;
INSERT INTO characters.item_instance (guid, itemEntry, owner_guid, count, durability, enchantments) VALUES (855499,556,6,5,0,'');
INSERT INTO characters.character_inventory (guid, bag, slot, item) VALUES (6,0,37,855499);
UPDATE characters.characters SET money=500000 WHERE guid=6;
