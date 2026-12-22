-- Starvation Effigy 245567 (summoned by Spirit of Hunger 245855, Den of Nalorakk) stands where it is summoned: CREATURE_STATIC_FLAG_SESSILE
-- (0x00000100). In stored Mythic Keystone logs none of 27 moves from its place. The entry has one row, DifficultyID 0, which every
-- difficulty falls back to.
UPDATE `creature_template_difficulty` SET `StaticFlags1` = `StaticFlags1` | 0x00000100 WHERE `Entry` = 245567;
