-- Deadmines (map 36), Scarlet Halls (map 1001) and Scholomance (map 1007)
-- normal-dungeon creatures carry a fixed max-level content tuning for difficulty 1, so the
-- Dungeon Finder seats a party against creatures far above the band the finder advertises (the
-- client draws "Level ??" and the creatures hit with their fixed-level damage).
-- Mechanism (observed live with `.bots scaling Nolen Trailbot 48229` in map 36, Deadmines,
-- rev 3ce6259418+):
-- Creature 'Kobold Digger' (entry 48229): spawn level 35, content tuning 1199
-- spawn tuning 1199 -> viewer tuning 1958, band [93..93] -> level 93 for a Chromie-Time
-- viewer (CONFIG_EXPANSION 11, MAX_LEVEL 90 + 3); with EMPTY viewer flags the base row is
-- level 35. LFGDungeons id 6 advertises ContentTuning 202, which redirects under bit 0 to
-- 1902 {MinLevel 7, MaxLevel 81} - i.e. a level-16 viewer gets level 16, not 93.
-- Creature 'Scarlet Scholar' (Scarlet Halls, map 1001): tuning 1185; its LFG tuning is 210
-- -> 1903 {10, 81}.
-- Creature 'Scholomance Acolyte' (Scholomance, map 1007): tuning 1187; its LFG tuning is 212
-- -> 1905 {15, 81}.
-- `Creature::ApplyLevelScaling` (Creature.cpp) resolves the tuning from the creature's own
-- `creature_template_difficulty` row for the map's difficulty before it ever looks at the map's
-- `MapDifficulty`; `GetLevelForTarget` then clamps the *viewer's* level into that band. The three
-- tunings above are fixed (MinLevel = MaxLevel = the expansion cap) and the LFG band the player
-- is promised lives only on the LFGDungeons row, not on the creature.
-- The audit behind this file (`tools/dungeon-scout/dungeon-scout tuning`) found only these three
-- dungeons with a real mismatch - by spawn percent, holidays excluded: Scholomance 360/381 (94.5%)
-- on CT 1187, Scarlet Halls 153/207 (73.9%) on CT 1185, Deadmines 186/420 (44.3%) on CT 1199.
-- Difficulty 2 (Heroic) has no row of its own for most of these creatures and reaches the tuning
-- through `DifficultyEntry(2)->FallbackDifficultyID = 1`. The tuning of the difficulty-1 row is
-- therefore materialized as an explicit difficulty-2 row first, so Heroic keeps exactly the values
-- it resolves before this file runs (1199/1185/1187) and only Normal changes. Idempotent: the
-- INSERT is IGNORE-keyed on the (Entry, DifficultyID) primary key and the UPDATE no longer matches
-- once it has run.
-- Not touched: `creature_template_difficulty` rows for DIFFICULTY_NONE (0) and magic-tuner rows
-- (81/1279) whose bands already scale to the viewer.

UPDATE `creature_template_difficulty` SET `ContentTuningID`=202 WHERE `Entry`=43778 AND `DifficultyID`=1;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=202 WHERE `Entry`=47162 AND `DifficultyID`=1;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=202 WHERE `Entry`=47297 AND `DifficultyID`=1;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=202 WHERE `Entry`=47403 AND `DifficultyID`=1;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=202 WHERE `Entry`=47404 AND `DifficultyID`=1;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=202 WHERE `Entry`=47626 AND `DifficultyID`=1;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=202 WHERE `Entry`=48266 AND `DifficultyID`=1;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=202 WHERE `Entry`=48284 AND `DifficultyID`=1;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=202 WHERE `Entry`=48417 AND `DifficultyID`=1;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=202 WHERE `Entry`=48418 AND `DifficultyID`=1;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=202 WHERE `Entry`=48419 AND `DifficultyID`=1;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=202 WHERE `Entry`=48420 AND `DifficultyID`=1;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=202 WHERE `Entry`=48421 AND `DifficultyID`=1;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=202 WHERE `Entry`=48451 AND `DifficultyID`=1;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=202 WHERE `Entry`=48521 AND `DifficultyID`=1;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=202 WHERE `Entry`=48522 AND `DifficultyID`=1;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=212 WHERE `Entry`=58633 AND `DifficultyID`=1;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=212 WHERE `Entry`=58662 AND `DifficultyID`=1;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=212 WHERE `Entry`=58722 AND `DifficultyID`=1;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=212 WHERE `Entry`=58757 AND `DifficultyID`=1;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=212 WHERE `Entry`=58822 AND `DifficultyID`=1;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=212 WHERE `Entry`=58823 AND `DifficultyID`=1;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=212 WHERE `Entry`=58875 AND `DifficultyID`=1;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=212 WHERE `Entry`=58917 AND `DifficultyID`=1;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=212 WHERE `Entry`=59080 AND `DifficultyID`=1;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=212 WHERE `Entry`=59099 AND `DifficultyID`=1;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=212 WHERE `Entry`=59100 AND `DifficultyID`=1;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=212 WHERE `Entry`=59167 AND `DifficultyID`=1;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=212 WHERE `Entry`=59184 AND `DifficultyID`=1;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=212 WHERE `Entry`=59193 AND `DifficultyID`=1;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=212 WHERE `Entry`=59200 AND `DifficultyID`=1;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=212 WHERE `Entry`=59304 AND `DifficultyID`=1;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=212 WHERE `Entry`=59316 AND `DifficultyID`=1;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=212 WHERE `Entry`=59359 AND `DifficultyID`=1;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=212 WHERE `Entry`=59368 AND `DifficultyID`=1;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=212 WHERE `Entry`=59467 AND `DifficultyID`=1;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=212 WHERE `Entry`=59501 AND `DifficultyID`=1;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=212 WHERE `Entry`=59503 AND `DifficultyID`=1;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=212 WHERE `Entry`=59613 AND `DifficultyID`=1;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=212 WHERE `Entry`=59614 AND `DifficultyID`=1;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=212 WHERE `Entry`=59929 AND `DifficultyID`=1;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=212 WHERE `Entry`=62731 AND `DifficultyID`=1;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=212 WHERE `Entry`=64563 AND `DifficultyID`=1;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=210 WHERE `Entry`=58676 AND `DifficultyID`=1;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=210 WHERE `Entry`=58683 AND `DifficultyID`=1;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=210 WHERE `Entry`=58684 AND `DifficultyID`=1;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=210 WHERE `Entry`=58685 AND `DifficultyID`=1;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=210 WHERE `Entry`=58756 AND `DifficultyID`=1;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=210 WHERE `Entry`=59155 AND `DifficultyID`=1;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=210 WHERE `Entry`=59175 AND `DifficultyID`=1;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=210 WHERE `Entry`=59191 AND `DifficultyID`=1;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=210 WHERE `Entry`=59198 AND `DifficultyID`=1;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=210 WHERE `Entry`=59209 AND `DifficultyID`=1;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=210 WHERE `Entry`=59240 AND `DifficultyID`=1;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=210 WHERE `Entry`=59241 AND `DifficultyID`=1;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=210 WHERE `Entry`=59299 AND `DifficultyID`=1;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=210 WHERE `Entry`=59302 AND `DifficultyID`=1;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=210 WHERE `Entry`=59303 AND `DifficultyID`=1;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=210 WHERE `Entry`=59309 AND `DifficultyID`=1;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=210 WHERE `Entry`=59372 AND `DifficultyID`=1;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=210 WHERE `Entry`=59373 AND `DifficultyID`=1;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=210 WHERE `Entry`=64764 AND `DifficultyID`=1;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=210 WHERE `Entry`=66091 AND `DifficultyID`=1;
