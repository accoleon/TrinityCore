# Item 1698: encounter policies in the guide files (slice slice-i1698, based on `bots` 4737d2336e)

The four Venomous Abyss encounter policies (Nek'zali the Soulcoiler 3470, The Twin Fangs 3421, The Coiled Altar 3429,
Ula'tek 3492) move from the compiled list in `BotEncounter.cpp` to `encounter` blocks of a guide file, compiled into
characters-DB tables and loaded at startup.

## What moved and what stays C++
Every field of `BotEncounter::Policy` is plain data: map, DungeonEncounter id, boss / priority / intercept / spread
entries, `BossShieldAura`, soaks, tank swap (aura, stacks, hold casts), `NoGoRadius`, stand, carried aura, walk-outs,
raid cooldown windows, tactic rules (verb, target selector, roles, conditions, `BotGapMs`). No reader keys a special case
on an entry or spell id (`rg` of every id over `src/server/game/Bots/` outside `BotEncounter.cpp`: none). What is code
stays C++ and the guide names it: the verbs (`TacticName`: slow, root, stun, knockback, grip), the target selectors
(`TacticTargetName`: `walking_add`, `walking_add_grip` = `WalkingAddGripTarget`), the role and condition bits, the class
ability table (`TacticTable`), and every reader's constants (grip reach, claim times, rim steps).

## The guide file
`the-venomous-abyss.guide`, for `dungeon_guides/` at the root: a raid has no dungeon guide (the raid finder walks the wing
by its own route), so the file is headed `raid The Venomous Abyss` and holds `map 3004` and the encounter blocks only; it
emits no guide step. Kept in `dungeon_guides/` rather than a sibling directory so one compiler, one file per instance map
and one map-uniqueness check cover dungeons and raids, and a dungeon file can carry its bosses' blocks the same way.

## The compiler (`dungeon-guide-encounters.patch`, applies with `git apply -p1` at the root)
`compile_dungeon_guide.py --encounters` parses the blocks of every guide file and writes one characters-DB migration:
`CREATE TABLE IF NOT EXISTS` for `bot_encounter`, `bot_encounter_unit`, `bot_encounter_soak`, `bot_encounter_hold_cast`,
`bot_encounter_walk_out`, `bot_encounter_raid_cooldown`, `bot_encounter_tactic`, then delete-all and insert (idempotent).
Checks: unknown lines and fields, repeats, ranges, a block without `boss`, a `stand` or carried distances without
`no_go`, a walking-add tactic without `spread`, a duplicate encounter id; online: creature entries in
`world.creature_template`, spell ids in the client `SpellName`, the id a client `DungeonEncounter` of the file's map,
and the verb / selector / role / condition names against the engine's `BotEncounter.cpp` (`--engine`). The default
(dungeon) output is unchanged for the existing guides (compared offline against the root compiler: only the header
path differs, from running out of the scratch copy). Tests: 44 pass (`test_dungeon_guide.py`; 25 before, 19 new), run on a
root-like copy with the patch applied.

The slice's migration `sql/updates/characters/master/2026_12_09_27_characters_bot_encounter_guides.sql` is that output
(`--encounters --write`, checked against the slice's world DB and the client DB2); `wow-sql-migration check`: ok.

## Engine
- `BotEncounter::LoadPolicies` reads the tables (prepared statements `CHAR_SEL_BOT_ENCOUNTER*`), orders the policies by
  map and block order, and publishes them; a reload keeps the old list alive for map threads holding a `Policy const*`.
  Called at startup beside the dungeon gates; `.bots encounter reload` re-reads, `.bots encounter dump` prints every field.
- The compiled list is gone (`Policies()` returns the loaded list).

## Dump match
`dump-before-compiled.txt` (`.bots encounter dump` on commit 1ad7e9625b, the compiled list), `dump-after-loaded.txt`
(same command after the loader boot), `dump-after-reload.txt` (after `.bots encounter reload`): `diff` prints nothing
(`dump-diff.txt` is empty). Floats print at 9 significant digits, so a float that differs in its last bit shows.

## Pull (organic raid finder, fresh roster `ka` = run 51's `wing1-vb.stage`, Hero track)
`wing1-ka.stage` (`stage-library check`: the one `role` finding of a finder roster; stage 501/501 ok). `bots.conf`:
`Bot.Raid.Enabled = 1`, `Bot.Raid.DungeonId = "3316"`, `Bot.Debug.SpellHits = 1`. The roster queued, walked the wing and
pulled on its own.

| | this pull | recent pulls |
|---|---|---|
| kill | 237.3 s | 241.8-265.5 s (run 53 pull 21 241.8 s, run 54 265.5 s; run 53 pull 13 241.0 s) |
| deaths | 0 | |
| Restless Amani at the well | 0 (`pull-notes-1.txt` `amani_at_well: {}`) | 0 |
| tactic casts (stun / slow / root / grip) | 14 / 12 / 6 / 0 (`tactic-counts-1.txt`) | run 1690 pull 5: 14 / 19 / 14 / 0 |
| `dps_spot_none` over 10 s, island exits | 0, 0 (`no-spot-encounter-1.txt`) | run 53 pull 21: 0, 0 |
| Stage One stand medians, from the well: ranged / healer / tank | 28.2 / 24.0 / 17.3 yd | run 1690 pull 5: 27.7 / 23.3 / 18.2 yd |

Encounter events of the pull (`encounter-events-1.txt`): stand (tank 35, tank_taunt 3, melee 241, ranged 370, healer 236,
rim 71), soak 12, tank_swap 6, walk_out 4, priority_mark 7. The Twin Fangs, The Coiled Altar and Ula'tek are checked by
the dump match only.

## Files
`the-venomous-abyss.guide`, `dungeon-guide-encounters.patch`, `dump-*.txt`, `wing1-ka.stage`, `acceptance.check` and
`.out`, `pull-encounter-1.txt|json` (`telemetry encounter 1 --wcl`), `pull-notes-1.txt` (run 32's `pull_notes.py`),
`tactic-counts-1.txt` (run 1690's `tactic_counts.py`), `no-spot-encounter-1.txt` (run 53's `no_spot.py`),
`encounter-events-1.txt`, RAW-WINDOWS.md.
