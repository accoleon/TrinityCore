-- The SPELL_EFFECT_LOOT table of a quest object's use spell, keyed by the effect's MiscValue: it gives the
-- quest's objective item.

DELETE FROM `spell_loot_template` WHERE `Entry`=125270;
INSERT INTO `spell_loot_template` (`Entry`, `ItemType`, `Item`, `Comment`) VALUES
(125270, 0, 224550, 'Tempered Placard');
