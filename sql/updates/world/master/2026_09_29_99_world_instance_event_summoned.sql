-- Roadmap items 205 / 210: the bosses a dungeon run's *full clear* excludes.
--
-- A run completes on "a full clear minus the script's event-summoned bosses"
-- (the decided shape, 2026-09-29 / decisions d5 + r8): `BotDungeonMgr::FullClear`
-- counts the boss encounters the map's `InstanceScript` knows
-- (`GetEncounterCount()` / `GetBossState(i)`), skips the ones the script has never
-- decided (`TO_BE_DECIDED`), and completes when the unfinished ones are covered by
-- the rows of this table. A boss whose creature the instance script *summons* has
-- no static spawn, so a clientless bot party can never trigger the event that
-- would make its encounter finish: counting it as "required" would hold the run
-- in the instance for ever (the reference's own reason - Voidspark's
-- `DungeonScript::event_summoned_bosses`, "a clientless bot squad can never
-- trigger the summon event").
--
-- How the rows below were built (repeatable):
--   1. population: every `kill` row of a compiled dungeon guide with an `npc_id`
--      (characters.bot_guide_step where instance_map is set) - the bosses a
--      guide-driven run is told to kill;
--   2. candidates: those whose entry has **no** `world.creature` row on that map
--      (`SELECT COUNT(*) FROM creature WHERE map = <map> AND id = <entry>` = 0),
--      on a map that has spawns at all (a map-wide empty map is a data gap, not a
--      summon) and whose Map.db2 InstanceType is 1 (a 5-man dungeon);
--   3. a candidate is authored **only** where reading the map's own script (or
--      `smart_scripts`) finds the summon - the file and class go in
--      `source_script`, so every row is checkable the way a `local_sql_fixes` row
--      carries its provenance. A candidate with no summon site is a *missing
--      spawn* (items 69/219), never masked here.
--
-- Verified for this file: maps 33, 90, 229, 552, 560, 595, 604 - and in each of them
-- the rows below cover **every** unkillable encounter the map's script knows, which
-- is what the count consumes (an event-summoned encounter is never DONE, so it
-- must be excluded once and only once). ***Map 34 (The Stockade) has NO rows:***
-- its `instance_the_stockade.cpp` summons nothing and all three of its boss
-- creatures (46383 Randolph Moloch, 46264 Lord Overheat, 46254 Hogger) have
-- `world.creature` spawns on the map (3 of 3, out of 143 spawns), so its run's
-- completion is a straight full clear of 3 encounters.
--
-- Deliberately NOT authored (the honest residual): every other candidate from
-- step 2. They are missing spawns rather than summons - maps 36 (Deadmines:
-- 47296/47739/49541 are the post-Cataclysm bosses our old-map spawn set does not
-- carry), 43 (Mutanus 3654 is summoned by a script path not found in this tree),
-- 109 (8443 Avatar of Hakkar: not verified), 329 (Stratholme's entries are a
-- *transformed* creature - 10813 Balnazzar is 10812 Dathrohan's other form - and
-- the live/undead sides' encounters were not audited), 1806+ (map-wide spawn gaps)
-- and everything on the maps whose Map.db2 InstanceType is not 1. A map whose rows
-- do not cover every unkillable encounter simply never reports a full clear: the
-- run keeps clearing, which is the safe direction (no premature completion).
--
-- Consumed by `BotDungeonMgr::LoadEventSummoned()` (world init) and read by
-- `BotDungeonMgr::FullClear(Player*, uint32&, uint32&, uint32&)`; the run's own log
-- line names the map's rows, so a decision can always be read back.

DROP TABLE IF EXISTS `instance_event_summoned`;
CREATE TABLE `instance_event_summoned` (
  `map`           SMALLINT UNSIGNED NOT NULL COMMENT 'instance map id (Map.db2)',
  `entry`         INT UNSIGNED      NOT NULL COMMENT 'creature entry of the boss the instance script summons (world.creature_template)',
  `source_script` VARCHAR(200)      NOT NULL DEFAULT '' COMMENT 'what summons it (script path and class, smart_scripts row, or the reason it cannot be reached at all)',
  PRIMARY KEY (`map`, `entry`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='Bosses a bot dungeon run''s full clear excludes: the instance script summons them, no static spawn places them (roadmap items 205/210)';

-- map 90 Gnomeregan: Grubbis (7361) arrives only from Blastmaster Emi Shortfuse's
-- escort (gnomeregan.cpp: me->SummonCreature(NPC_GRUBBIS, SpawnPosition[15], ...),
-- escort step 8); the encounter the script tracks for that event
-- (DATA_BLASTMASTER_EVENT, DungeonEncounter 379) is the one it is.
INSERT INTO `instance_event_summoned` (`map`, `entry`, `source_script`) VALUES
(90, 7361, 'src/server/scripts/EasternKingdoms/Gnomeregan/gnomeregan.cpp (npc_blastmaster_emi_shortfuse, escort step 8; encounter DATA_BLASTMASTER_EVENT/379)');

-- map 229 Lower Blackrock Spire: two of its five encounters cannot be reached by a
-- bot party.
--   * Urok Doomhowl (10584): no spawn at all; the instance's EVENT_UROK_DOOMHOWL
--     body is empty in this tree (instance_blackrock_spire.cpp), so the boss is
--     unreachable whether or not a party triggered the event.
--   * Gizrul the Slavener (10268): summoned by Halycon's death
--     (boss_halycon.cpp: me->SummonCreature(NPC_GIZRUL_THE_SLAVENER, ...)).
INSERT INTO `instance_event_summoned` (`map`, `entry`, `source_script`) VALUES
(229, 10584, 'src/server/scripts/EasternKingdoms/BlackrockMountain/BlackrockSpire/instance_blackrock_spire.cpp (EVENT_UROK_DOOMHOWL - the summon body is empty here, so the boss is unreachable either way)'),
(229, 10268, 'src/server/scripts/EasternKingdoms/BlackrockMountain/BlackrockSpire/boss_halycon.cpp (SummonCreature(NPC_GIZRUL_THE_SLAVENER) on Halycon''s death)');

-- map 552 The Arcatraz: Harbinger Skyriss (20912) is released by the warden/prisoner
-- event (arcatraz.cpp, the fifth prisoner: me->SummonCreature(NPC_SKYRISS,
-- PrisonerSpawnPos[4], TEMPSUMMON_MANUAL_DESPAWN)). The map's other encounter,
-- Wrath-Scryer Soccothrates, has a static spawn.
INSERT INTO `instance_event_summoned` (`map`, `entry`, `source_script`) VALUES
(552, 20912, 'src/server/scripts/Outland/TempestKeep/arcatraz/arcatraz.cpp (the warden''s prisoner release, EVENT_RELEASE_5_3; encounter DATA_HARBINGER_SKYRISS/1914)');

-- map 560 The Escape from Durnholde (Old Hillsbrad Foothills): all three of its
-- encounters are driven by Thrall's escort, which a bot party never starts.
--   * Lieutenant Drake (17848): instance_old_hillsbrad.cpp,
--     instance->SummonCreature(DRAKE_ENTRY, ...) when the escort reaches the keep.
--   * Captain Skarloc (17862): old_hillsbrad.cpp, escort step 29
--     (me->SummonCreature(ENTRY_SCARLOC, ...)).
--   * Epoch Hunter (18096): old_hillsbrad.cpp, at the end of the escort
--     (me->SummonCreature(ENTRY_EPOCH, ...)).
INSERT INTO `instance_event_summoned` (`map`, `entry`, `source_script`) VALUES
(560, 17848, 'src/server/scripts/Kalimdor/CavernsOfTime/EscapeFromDurnholdeKeep/instance_old_hillsbrad.cpp (SummonCreature(DRAKE_ENTRY) on the escort''s keep step)'),
(560, 17862, 'src/server/scripts/Kalimdor/CavernsOfTime/EscapeFromDurnholdeKeep/old_hillsbrad.cpp (npc_thrall_old_hillsbrad, escort step 29)'),
(560, 18096, 'src/server/scripts/Kalimdor/CavernsOfTime/EscapeFromDurnholdeKeep/old_hillsbrad.cpp (npc_thrall_old_hillsbrad, the end of the escort)');

-- map 595 The Culling of Stratholme: all four encounters come from Arthas's
-- scripting, which a bot party never starts - the crates, the wave events and the
-- two Arthas scenes.
--   * Meathook (26529) / Salramm the Fleshcrafter (26530):
--     instance_culling_of_stratholme.cpp, WAVE_MEATHOOK / WAVE_SALRAMM
--     (instance->SummonCreature(NPC_MEATHOOK|NPC_SALRAMM, ...)).
--   * Chrono-Lord Epoch (26532): npc_arthas.cpp, RP3_EVENT_EPOCH_SPAWN.
--   * Mal'Ganis (26533): npc_arthas.cpp, RP5/RP2 (instance->instance->SummonCreature(NPC_MALGANIS, ...)).
INSERT INTO `instance_event_summoned` (`map`, `entry`, `source_script`) VALUES
(595, 26529, 'src/server/scripts/Kalimdor/CavernsOfTime/CullingOfStratholme/instance_culling_of_stratholme.cpp (WAVE_MEATHOOK)'),
(595, 26530, 'src/server/scripts/Kalimdor/CavernsOfTime/CullingOfStratholme/instance_culling_of_stratholme.cpp (WAVE_SALRAMM)'),
(595, 26532, 'src/server/scripts/Kalimdor/CavernsOfTime/CullingOfStratholme/npc_arthas.cpp (RP3_EVENT_EPOCH_SPAWN)'),
(595, 26533, 'src/server/scripts/Kalimdor/CavernsOfTime/CullingOfStratholme/npc_arthas.cpp (RP5/RP2 Arthas scenes)');

-- map 604 Gundrak: Eck the Ferocious (29932) appears only when the Dwellers around
-- his spawn point are all dead (instance_gundrak.cpp:
-- unit->SummonCreature(NPC_ECK_THE_FEROCIOUS, EckSpawnPoint, ...)) - an event a
-- clientless party has no way to trigger. The map's other four encounters have
-- static spawns. (The guide's kill rows also name 29573 Drakkari Elemental, which
-- is *not* an encounter of the script - it is Moorabi's own summon - so it is not
-- authored here.)
INSERT INTO `instance_event_summoned` (`map`, `entry`, `source_script`) VALUES
(604, 29932, 'src/server/scripts/Northrend/Gundrak/instance_gundrak.cpp (the Dwellers event, SummonCreature(NPC_ECK_THE_FEROCIOUS, EckSpawnPoint))');

-- map 33 Shadowfang Keep: Apothecary Hummel (36296) has one spawn, creature guid
-- 146623, and it belongs to game_event 8 (Love is in the Air), so outside the
-- holiday no static spawn exists; his fight starts from gossip
-- (boss_apothecary_hummel.cpp), which a clientless party never opens. The map's
-- other five encounters have static spawns.
INSERT INTO `instance_event_summoned` (`map`, `entry`, `source_script`) VALUES
(33, 36296, 'game_event 8 (Love is in the Air) holiday-only spawn, creature guid 146623; the fight starts from gossip (boss_apothecary_hummel.cpp), encounter BOSS_APOTHECARY_HUMMEL/2879');
