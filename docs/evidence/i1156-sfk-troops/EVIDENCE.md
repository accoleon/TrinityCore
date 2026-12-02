# Item 1156 run 1 - Shadowfang Keep (map 33) troop progression port

Slice slice-i1156, tree branch slice/slice-i1156. Sources: CPP master b061f46ef8
(`instance_shadowfang_keep.cpp`, `shadowfang_keep.cpp`, `sql/old/custom/world/34_2020_02_21/custom_2020_01_07_00 .. 01_09_03`,
the troop `creature_text` of `custom_2018_12_21_00_world_updatepack.sql`). Converter: one-shot offline script, not kept.

## What the SQL file holds (`sql/updates/world/master/2026_12_01_07_world_sfk_troop_progression.sql`)
- spawn groups 12194-12214 (CPP 412-432 + 11782), 81 troop creatures at `@CGUID+n`, `@CGUID` = 12196000 (CPP guids 395100.. + 11800900),
  block `@CGUID+0..+288`; both blocks empty on the slice DB and (read-only SELECT) on `wowmidnight-db` before use.
- master rows replaced (deleted): Deathstalker Commander Belmont 47293 x6 (370992, 371089, 371160, 371221, 371289, 371321),
  Veteran Forsaken Trooper 47030 x20, Forsaken Blightspreader 47031 x10, High Warlord Cromush 47294 x3 (371220, 371262, 371300),
  Forsaken Trooper 47865 x5 (370978, 370980, 370988, 370993, 370996; no CPP replacement, they are Horde troop set) and their creature_addon rows.
- the 200 Disease Cloud (23837) master rows are CPP's cloud rows (every CPP position has a master row within 1 yard): moved into
  the cloud groups 12196-12200 (not duplicated) and given the Disease Cloud aura 88198 as CPP does; Alliance parties no longer see them.
- creature_template AIName SmartAI for 47006, 47027, 47030, 47031, 47293, 47294; creature_template_addon of those deleted, 47031 re-added (CPP).
- smart_scripts: per-guid scripts (negative guid) and 22 action lists 4700600-02, 4702700-06, 4703000-05, 4729300-03, 4729400-01.
  Master differences handled: action 97 (jump) params `SpeedXY, minHeight, maxHeight, unused` and an absolute position target
  (CPP self target + absolute xyz -> target type 8); an action list row's `link` removed (master loader rejects a link to a non-LINK event).
- creature_text 47006 (0-14), 47027 (0,1), 47293 (0-12), 47294 (0-3) (BroadcastTextId set where one id matches the text), 43679 group 0
  (master's 43679 groups 1-26 are Tol Barad and stay); waypoint path of Bloodfang Berserker (-> waypoint_path/_node, `PathId` = guid*10);
  areatrigger_scripts 255, 256 (gargoyle), 6422, 6424, 6425, 6431 (all six exist in AreaTrigger.db2 for map 33).
- deferred to run 2 (boss script rows): boss `spell_script_names`, boss `creature_text`, Lord Walden / Baron Silverlaine waypoints and
  Walden conditions (CPP 2020_01_10_00/01), `spell_sfk_shield_of_bones`, creature_template `unit_flags2` 33556480 of 47031,
  Flight of Cromush 47294 (master has no creature_template_movement Flight column; Cromush is summoned), texts of 48124/47862 (not troop flow).

## Instance script
`instance_shadowfang_keep.cpp`: team of the first player in `OnPlayerEnter`; entrance group, disease clouds, dead troops from saved state;
`SetBossState` (compares the data id, `find` into the group map, no dereference of an empty team: spawns wait for `OnPlayerEnter`),
`SetData` (outside troops, Godfrey intro), `DespawnPreviousTroups`. `OnUnitDeath` still ends the five bosses. Item 1107's DoorData rows are removed:
the three doors are managed in the script (a DoorData row for Arugal's Lair `OpenWhenNotInProgress` would hold it open from the start).
- `OnGameObjectCreate` restores each door open from the saved boss state (closed otherwise).
- `Update`: a door whose boss is DONE and that the instance sees `GO_STATE_ACTIVE` = `opened by troop`; still closed after the fallback delay =
  opened by the script (`opened by fallback`); an opened door that a late SmartAI activation toggles closed is set open again (log line `door N set open`).
- Arugal's Lair is closed while Lord Godfrey is IN_PROGRESS: `SetBossState(BOSS_LORD_GODFREY)` and `Update` run `ApplyDoorStates`, which sets
  the opened door to `GO_STATE_READY` for that state and back to `GO_STATE_ACTIVE` otherwise.
- Deviation from the decided 60 s fallback, for Arugal's Lair only: its troop is the Godfrey intro group (areatrigger 6431), which spawns
  well after 60 s (instance 1 of boot 1: Walden DONE 04:22:16, intro group 04:24:29 = +133 s, fallback fired at +60.0 s before the troop could).
  Its fallback now counts 60 s from the intro group's spawn (at most 300 s after Walden DONE). `DoorFallbackDelay` / `LairIntroWaitCap` in the
  file; `LairIntroWaitCap = DoorFallbackDelay` restores the decided rule.
- Log lines (`scripts.sfk`): spawn/despawn group, door opened by troop|fallback, `boss <id> state`, `troop census 8s after entry`.
  Server.log needs `Logger.scripts.sfk=3,Console Server` (and a timestamp appender flag) to carry them.
- CPP omission fixed: the entrance Disease Clouds group (Horde) was never spawned by CPP's script; it spawns with the Horde entrance group.

## Runs (finder-formed all-bot parties, dungeon 8, fresh instances; times UTC)
Pool: the template roster holds 44 Alliance and 1 Horde character, so the finder forms Alliance parties only. A Horde pool was added to the
slice with `.bots create` (+ `bots mode staged`, `character level 13`): 9 Horde bots, then 5 replaced after a stuck party; the finder formed every
party (no GM team forcing). `Bot.Dungeon.PartiesPerDungeon` 3 then 6 (queue slots held by the Alliance bots kept the Horde bots out at 3).

| party | instance | team | entry spawn | census 8 s after entry | Ashbury DONE -> door 18895 | Walden DONE -> 18972 | -> 18971 | Godfrey DONE |
|---|---|---|---|---|---|---|---|---|
| Alliance (fresh, boot 3) | 4 | ALLIANCE | 04:51:14 group 12194 | 47006x1 47027x6 | 04:53:41 -> troop +54.5 s | 05:12:07 -> troop +34.9 s | troop +209.8 s (intro group 05:15:18) | 05:17:36 |
| Horde (fresh, boot 4) | 2 | HORDE | 05:18:14 groups 12195, 12196 | 47030x4 47031x2 47293x1 | 05:20:20 -> troop +35.2 s | 05:36:14 -> troop +30.0 s | troop +189.8 s (intro group 05:39:06) | 05:40:30 |

Resumed runs after a restart (instances 1 and 3, boots 2-3) also ended with Godfrey DONE (04:50:38, 04:52:56) and doors by troop
(+54.5, +34.9, +216.3 s / +54.4, +34.9, +143.6 s); their entry lines are not clean (the bots were already inside).
The only `fallback`: boot 1, instance 1 (Alliance, decided 60 s rule) door 18971 at +60.0 s, 04:23:16. Cause from the SmartAI: 18971 is
activated by action list 4700602 (id 4), run by the Ivar Bloodfang of group 12213, which spawns only from areatrigger 6431
(`SetData(DATA_GODFREY_INTRO_SPAWN)`), 133 s after Walden DONE. The Walden troop lists 4700601 / 4729302 only activate 224839 (18972).
With the adjusted rule no fallback fired in boots 3-4.
Horde party 1 of boot 2-3 wiped 14 times and never finished after the restart (guide step carried over into a new instance): framework, see Blockers in the report.
Raw windows: `RAW-WINDOWS.md`. Acceptance check of the static state: `static.check`.
