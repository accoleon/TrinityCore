-- Default named talent builds of Affliction, Protection warrior, Windwalker and Discipline: the most common full loadout of the
-- Warcraft Logs reference players of the Nek'zali raid finder kill (encounter 3470), client loadout export string. It replaces the
-- Venomous Abyss sample's row (or the compiled build, for Protection warrior).
DELETE FROM `bot_talent_named_build` WHERE `name` IN ('warrior-protection-default', 'windwalker-default');
INSERT INTO `bot_talent_named_build` (`name`,`spec_id`,`export_string`,`source`) VALUES
('warrior-protection-default',73,'CkEAAAAAAAAAAAAAAAAAAAAAA0yAAAjZGzMzYGzmZmlZMGjGzYGLzMzMDzYmBAAAALDAzYAGYD2WMaMDgZBzsBzMmBzCAMzAAwAGD','Warcraft Logs Nek''zali raid finder: most common full loadout, 13 of 295 players, median dps 75673'),
('windwalker-default',269,'C0QAAAAAAAAAAAAAAAAAAAAAAMzYAMGbzMz2MAAAAAAAAAAAALDzEmxywAmxwMzMDz2wMMLzEAwiZ2mZGzMzMAA2AgZZWamZmFAMwMDAswAGwA','Warcraft Logs Nek''zali raid finder: most common full loadout, 15 of 297 players, median dps 144421');
