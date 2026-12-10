-- The Venomous Abyss (map 3004): the RP copies of the encounter creatures stay friendly (35), as the trash migration
-- 2026_12_06_01 left them: First Mate Nama 262172 and Trader Gebbo 262174 (spawned on The Lost Explorers' platform beside
-- the bosses 261835 and 261848), Vashnik 266403, Mor'zahi 267077 and Gore Rattle 267418. The spawned-creature faction
-- migration 2026_12_08_14 took LoreWalker's hostile 14 for them: a hostile copy carries no script and no encounter, and the
-- raid spends its damage on it. Guarded by faction 14, so a later source change is not overwritten.
UPDATE `creature_template` SET `faction` = 35 WHERE `entry` IN (262172, 262174, 266403, 267077, 267418) AND `faction` = 14;
