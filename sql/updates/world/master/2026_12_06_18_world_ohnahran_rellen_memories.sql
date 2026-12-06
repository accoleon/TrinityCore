-- Rellen, the Learned (66834): the cave's Offering Basket (380509), Torch (377178), Spear (377187) and Bow (377188).
-- Each is a player-cast goober: the basket's 385447 credits Offerings made (194679) and, 5.5 s later, Rellen summoned
-- (195199); a weapon's spell (384342 / 384563 / 384589) credits its "acquired" objective and puts the Witness Rellen
-- override bar (2217 / 2219 / 2221) on the player, whose spell (384389 / 384564 / 384588) credits the "used" objective
-- and, 5 s later, the beast's "slain" objective (385430 Shadespinner 190963, 385437 Thunderspine 190954,
-- 385439 Slyvern 190964).
-- Every weapon and Witness Rellen spell requires the caster aura Aura Required [DNT] (384386), which no spell applies:
-- it is held in Ohn'ahran Plains (13645, the spells' AreaGroup 7600) while 66834 is incomplete.
DELETE FROM `gameobject` WHERE `guid` BETWEEN 99471507 AND 99471510;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(99471507, 380509, 2444, 0, 0, '0', 0, 0, 0, -1, -1499.5, 3782.68, 472.799, 2.45203, 0, 0, -0.94115, -0.33799, 300, 255, 1, '', NULL, 0),
(99471508, 377178, 2444, 0, 0, '0', 0, 0, 0, -1, -1501.73, 3777.27, 472.868, 3.57908, 0, 0, -0.976171, 0.217002, 300, 255, 1, '', NULL, 0),
(99471509, 377187, 2444, 0, 0, '0', 0, 0, 0, -1, -1495.88, 3787.07, 472.899, 0.790913, 0, 0, -0.385229, -0.922821, 300, 255, 1, '', NULL, 0),
(99471510, 377188, 2444, 0, 0, '0', 0, 0, 0, -1, -1493.65, 3787.88, 472.778, 1.26608, 0, 0, -0.591598, -0.806233, 300, 255, 1, '', NULL, 0);

DELETE FROM `spell_area` WHERE `spell` = 384386 AND `area` = 13645;
INSERT INTO `spell_area` (`spell`, `area`, `quest_start`, `quest_end`, `aura_spell`, `racemask`, `gender`, `flags`, `quest_start_status`, `quest_end_status`) VALUES
(384386, 13645, 66834, 0, 0, 0, 2, 3, 8, 11);
