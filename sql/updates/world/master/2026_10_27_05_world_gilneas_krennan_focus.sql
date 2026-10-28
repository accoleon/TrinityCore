-- Quest 14293 "Save Krennan Aranas": 68219 Rescue Krennan has SpellCastingRequirements RequiresSpellFocus 1630,
-- and its focus object is gameobject 195660 "Krennan Aranas Focus" (type 8 SPELL_FOCUS, Data0 1630, radius 20).
-- No world data here or in the LoA 5.4.8 dump spawns 195660, so the cast always failed with
-- SPELL_FAILED_REQUIRES_SPELL_FOCUS (123).
-- Position: Krennan Aranas in the tree, creature 35753 spawn 376850 (-1673.24, 1344.8, 18.9827, phase 171).
-- The focus belongs to that NPC; the point is derived from his spawn, not a sniffed spawn of 195660.
DELETE FROM `gameobject` WHERE `guid` = 70705000;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(70705000,195660,654,4755,4757,'0',0,171,0,-1,-1673.24,1344.8,18.9827,0,0,0,0,1,120,255,1,'',NULL,0);
