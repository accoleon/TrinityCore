-- SPELL_EFFECT_LOOT tables of quest reward spells, keyed by the effect's MiscValue: each gives one recommendation item.
DELETE FROM `spell_loot_template` WHERE `Entry` IN (133787,133788,133789);
INSERT INTO `spell_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES
(133787,0,246166,100,0,1,0,1,1,'Farstrider Recommendation'),
(133788,0,246167,100,0,1,0,1,1,'Blood Knight Recommendation'),
(133789,0,246168,100,0,1,0,1,1,'Magister Recommendation');
