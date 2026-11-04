-- Quest 24438 "Exodus" (Worgen starter, map 654, Greymane Manor): objective 389199 is creature 44928 (Stagecoach
-- Carriage) x1, and neither 44928 nor Stagecoach Harness 38755 had a spawn, so nothing could credit it
-- (run 4: objective_no_credit, "objective 389199 (creature 44928) has no spawn anywhere").
--
-- 12.x DB2 check (dev-tools/wowdb2): the carriage's spellclick 72767 (npc_spellclick_spells 44928 / 38755, already in
-- this DB) is SpellEffect 73081 SUMMON (28) creature 43336 "Stagecoach Harness" (SummonProperties 3105, Control 4 =
-- vehicle, ride spell 72764) at TARGET_DEST_CASTER_SUMMON, and SpellEffect 763295 KILL_CREDIT (90) 44928 on the
-- caster - the click itself is the objective's credit.
--
-- Spawn points: wowhead npc 44928 g_mapperData Gilneas (uiMap 179) 28.8,54.0 and npc 38755 29.0,54.2 (cached by
-- tools/spawn-scout fetch, /home/accoleon/wowmidnight-runtime/cache/wowhead/npc/{44928,38755}.html.gz), converted with
-- spawn-scout's uimap_world (UiMapAssignment); uiMap 179 maps Zygor's "clicknpc Stagecoach Carriage##44928
-- |goto Gilneas/0 28.88,54.19" to the compiled guide point (-1670.19, 2531.06) exactly. z is the map height at each
-- point (.bots position: vmap 97.8 / 97.9). Orientation is not in the source (0).
-- Phase 186 (spell 69484, spell_area 14466 rewarded -> 24676 rewarded) is the phase 24438 is held in; Prince Liam
-- 37065, its ender, is spawned in it too.

DELETE FROM `creature` WHERE `map` = 654 AND `id` IN (44928, 38755);
SET @CGUID := (SELECT MAX(`guid`) + 1 FROM `creature`);
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(@CGUID,     44928,654,4714,0,'0',0,186,0,-1,0,0,-1666.21,2533.58,97.8,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,0),
(@CGUID + 1, 38755,654,4714,0,'0',0,186,0,-1,0,0,-1670.40,2527.29,97.9,0,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,0);
