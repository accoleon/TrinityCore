-- The class each class-only leveling guide belongs to, read by BotGuideMgr beside `bot_guide_map`. `source` is the guide's own marker:
-- `key-segment` a path segment that is a class name, `meta` the guide's RegisterGuide condition, `steps` the class conditions on
-- its steps. A guide with no row is open to every class. tools/guide-compiler writes these rows for every guide at an import, so
-- the rows here fill only an empty table.
INSERT INTO `bot_guide_class` (`guide`, `class`, `source`)
SELECT s.* FROM (
SELECT 'Leveling Guides\\Boosted Characters\\Boosted Character Death Knight Intro' AS `guide`, 6 AS `class`, 'meta' AS `source` UNION ALL
SELECT 'Leveling Guides\\Legion (10-70)\\Death Knight\\Death Knight Intro & Artifacts', 6, 'key-segment' UNION ALL
SELECT 'Leveling Guides\\Legion (10-70)\\Death Knight\\Death Knight Order Hall Quests', 6, 'key-segment' UNION ALL
SELECT 'Leveling Guides\\Starter Guides\\Allied Race Death Knight Starter', 6, 'meta' UNION ALL
SELECT 'Leveling Guides\\Starter Guides\\Death Knight Starter', 6, 'meta' UNION ALL
SELECT 'Leveling Guides\\Boosted Characters\\Boosted Character Demon Hunter Intro', 12, 'meta' UNION ALL
SELECT 'Leveling Guides\\Legion (10-70)\\Demon Hunter\\Demon Hunter Intro & Artifacts', 12, 'key-segment' UNION ALL
SELECT 'Leveling Guides\\Legion (10-70)\\Demon Hunter\\Demon Hunter Order Hall Quests', 12, 'key-segment' UNION ALL
SELECT 'Leveling Guides\\Starter Guides\\Demon Hunter Starter', 12, 'meta' UNION ALL
SELECT 'Leveling Guides\\Boosted Characters\\Boosted Character Druid Intro', 11, 'meta' UNION ALL
SELECT 'Leveling Guides\\Legion (10-70)\\Druid\\Druid Intro & Artifacts', 11, 'key-segment' UNION ALL
SELECT 'Leveling Guides\\Legion (10-70)\\Druid\\Druid Order Hall Quests', 11, 'key-segment' UNION ALL
SELECT 'Leveling Guides\\Dragonflight (10-70)\\Augmentation Questline (Evoker)', 13, 'meta' UNION ALL
SELECT 'Leveling Guides\\Legion (10-70)\\Evoker\\Evoker Intro', 13, 'key-segment' UNION ALL
SELECT 'Leveling Guides\\Starter Guides\\Dracthyr Starter (10-15)', 13, 'meta' UNION ALL
SELECT 'Leveling Guides\\Battle for Azeroth (10-70)\\Hati''s Sacrifice', 3, 'meta' UNION ALL
SELECT 'Leveling Guides\\Boosted Characters\\Boosted Character Hunter Intro', 3, 'meta' UNION ALL
SELECT 'Leveling Guides\\Legion (10-70)\\Hunter\\Hunter Intro & Artifacts', 3, 'key-segment' UNION ALL
SELECT 'Leveling Guides\\Legion (10-70)\\Hunter\\Hunter Order Hall Quests', 3, 'key-segment' UNION ALL
SELECT 'Leveling Guides\\Boosted Characters\\Boosted Character Mage Intro', 8, 'meta' UNION ALL
SELECT 'Leveling Guides\\Legion (10-70)\\Mage\\Mage Intro & Artifacts', 8, 'key-segment' UNION ALL
SELECT 'Leveling Guides\\Legion (10-70)\\Mage\\Mage Order Hall Quests', 8, 'key-segment' UNION ALL
SELECT 'Leveling Guides\\Boosted Characters\\Boosted Character Monk Intro', 10, 'meta' UNION ALL
SELECT 'Leveling Guides\\Legion (10-70)\\Monk\\Monk Intro & Artifacts', 10, 'key-segment' UNION ALL
SELECT 'Leveling Guides\\Legion (10-70)\\Monk\\Monk Order Hall Quests', 10, 'key-segment' UNION ALL
SELECT 'Leveling Guides\\Pandaria (10-70)\\Peak of Serenity\\Monk Daily', 10, 'meta' UNION ALL
SELECT 'Leveling Guides\\Pandaria (10-70)\\Peak of Serenity\\Monk Daily Quest', 10, 'meta' UNION ALL
SELECT 'Leveling Guides\\Pandaria (10-70)\\Peak of Serenity\\Monk Quest 10', 10, 'meta' UNION ALL
SELECT 'Leveling Guides\\Pandaria (10-70)\\Peak of Serenity\\Monk Quest 40', 10, 'meta' UNION ALL
SELECT 'Leveling Guides\\Pandaria (10-70)\\Peak of Serenity\\Monk Quest 50', 10, 'meta' UNION ALL
SELECT 'Leveling Guides\\Pandaria (10-70)\\Peak of Serenity\\Monk Quest 60', 10, 'meta' UNION ALL
SELECT 'Leveling Guides\\Pandaria (10-70)\\Peak of Serenity\\Monk Quest 70', 10, 'meta' UNION ALL
SELECT 'Leveling Guides\\Pandaria (10-70)\\Peak of Serenity\\Monk Quest 80', 10, 'meta' UNION ALL
SELECT 'Leveling Guides\\Pandaria (10-70)\\Peak of Serenity\\Monk Quest 90', 10, 'meta' UNION ALL
SELECT 'Leveling Guides\\Pandaria (10-70)\\Peak of Serenity\\Monk Quests', 10, 'meta' UNION ALL
SELECT 'Leveling Guides\\Boosted Characters\\Boosted Character Paladin Intro', 2, 'meta' UNION ALL
SELECT 'Leveling Guides\\Legion (10-70)\\Paladin\\Paladin Intro & Artifacts', 2, 'key-segment' UNION ALL
SELECT 'Leveling Guides\\Legion (10-70)\\Paladin\\Paladin Order Hall Quests', 2, 'key-segment' UNION ALL
SELECT 'Leveling Guides\\Battle for Azeroth (10-70)\\Xal''atath''s Gambit - Priest', 5, 'meta' UNION ALL
SELECT 'Leveling Guides\\Boosted Characters\\Boosted Character Priest Intro', 5, 'meta' UNION ALL
SELECT 'Leveling Guides\\Legion (10-70)\\Priest\\Priest Intro & Artifacts', 5, 'key-segment' UNION ALL
SELECT 'Leveling Guides\\Legion (10-70)\\Priest\\Priest Order Hall Quests', 5, 'key-segment' UNION ALL
SELECT 'Leveling Guides\\Boosted Characters\\Boosted Character Rogue Intro', 4, 'meta' UNION ALL
SELECT 'Leveling Guides\\Legion (10-70)\\Rogue Pickpocketing Quest Line', 4, 'steps' UNION ALL
SELECT 'Leveling Guides\\Legion (10-70)\\Rogue\\Rogue Intro & Artifacts', 4, 'key-segment' UNION ALL
SELECT 'Leveling Guides\\Legion (10-70)\\Rogue\\Rogue Order Hall Quests', 4, 'key-segment' UNION ALL
SELECT 'Leveling Guides\\Boosted Characters\\Boosted Character Shaman Intro', 7, 'meta' UNION ALL
SELECT 'Leveling Guides\\Legion (10-70)\\Shaman\\Shaman Intro & Artifacts', 7, 'key-segment' UNION ALL
SELECT 'Leveling Guides\\Legion (10-70)\\Shaman\\Shaman Order Hall Quests', 7, 'key-segment' UNION ALL
SELECT 'Leveling Guides\\Boosted Characters\\Boosted Character Warlock Intro', 9, 'meta' UNION ALL
SELECT 'Leveling Guides\\Dragonflight (10-70)\\Some Wicked Things (Warlock)', 9, 'meta' UNION ALL
SELECT 'Leveling Guides\\Legion (10-70)\\Warlock\\Warlock Intro & Artifacts', 9, 'key-segment' UNION ALL
SELECT 'Leveling Guides\\Legion (10-70)\\Warlock\\Warlock Order Hall Quests', 9, 'key-segment' UNION ALL
SELECT 'Leveling Guides\\Boosted Characters\\Boosted Character Warrior Intro', 1, 'meta' UNION ALL
SELECT 'Leveling Guides\\Legion (10-70)\\Warrior\\Warrior Intro & Artifacts', 1, 'key-segment' UNION ALL
SELECT 'Leveling Guides\\Legion (10-70)\\Warrior\\Warrior Order Hall Quests', 1, 'key-segment'
) s
 WHERE NOT EXISTS (SELECT 1 FROM `bot_guide_class`);
