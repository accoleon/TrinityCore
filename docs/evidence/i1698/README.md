# Item 1698: encounter policies in the guide files (slice slice-i1698, rebased onto `bots` 4390364fd8)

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

The slice's migration `sql/updates/characters/master/2026_12_09_28_characters_bot_encounter_guides.sql` is that output
(`--encounters --write`, checked against the slice's world DB and the client DB2); `wow-sql-migration check`: ok.

## Engine
- `BotEncounter::LoadPolicies` reads the tables (prepared statements `CHAR_SEL_BOT_ENCOUNTER*`), orders the policies by
  map and block order, and publishes them; a reload keeps the old list alive for map threads holding a `Policy const*`.
  Called at startup beside the dungeon gates; `.bots encounter reload` re-reads, `.bots encounter dump` prints every field.
- The compiled list is gone (`Policies()` returns the loaded list).

## Dump match
`dump-before-compiled.txt` (`.bots encounter dump` on the first commit, the compiled list), `dump-after-loaded.txt`
(same command after the loader boot), `dump-after-reload.txt` (after `.bots encounter reload`), `dump-after-final-base.txt`
(the loader rebased onto `bots` 4390364fd8, the final binary 6a86a37400): `diff` against the compiled dump prints nothing
for each (`dump-diff.txt` is empty). Floats print at 9 significant digits, so a float that differs in its last bit shows.

## Pulls (organic raid finder, fresh rosters of run 51's `wing1-vb.stage`, Hero track)
Each roster is a fresh suffix (`wing1-<suffix>.stage`; `stage-library check`: the one `role` finding of a finder
roster; every stage 501/501 ok); the previous roster was released (`release-*.stage`, goal none) right after each
restart. `bots.conf`: `Bot.Raid.Enabled = 1`, `Bot.Raid.DungeonId = "3316"`, `Bot.Debug.SpellHits = 1`;
`Bot.Raid.PartiesPerWing = 2` for pulls 4-7 (two rosters in parallel). Every roster queued, walked the wing and pulled
on its own.

| pull | roster | binary | kill | deaths | Amani at the well | tactic casts stun / slow / root / grip | Soulcoil Ignition | `dps_spot_none` > 10 s |
|---|---|---|---|---|---|---|---|---|
| 1 | ka | loader on `bots` 4737d2336e (built 1ad7e9625b+) | 237.3 s | 0 | 0 | 14 / 12 / 6 / 0 | 6 | 0 |
| 2 | kb | loader on `bots` cf3fda3d77 (fd31bc34dc) | 275.7 s | 0 | 0 | 14 / 13 / 8 / 0 | 10 | 0 |
| 3 | kc | loader on `bots` 9b2b7880ab (2cc9781219) | 311.4 s | 0 | 0 | 25 / 33 / 24 / 0 | 10 | 0 |
| 4 | kd | **baseline**: `bots` 4390364fd8, no loader | 254.1 s | 0 | 0 | 9 / 19 / 8 / 0 | 7 | 1 (Wgdruidkd 15.2 s) |
| 5 | ke | **baseline**: `bots` 4390364fd8, no loader | 245.0 s | 0 | 0 | 14 / 25 / 15 / 0 | 8 | 0 |
| 6 | kg | loader on `bots` 4390364fd8 (6a86a37400, final) | 245.3 s | 0 | 0 | 10 / 13 / 5 / 0 | 6 | 0 |
| 7 | kf | loader on `bots` 4390364fd8 (6a86a37400, final) | 258.7 s | 0 | 0 | 16 / 19 / 10 / 0 | 7 | 0 |

Stage One stand medians from the well (ranged / healer / tank / melee, `pull-notes-<n>.txt`): pull 1 28.2 / 24.0 / 17.3 /
11.4; baseline 4 28.2 / 23.5 / 17.5 / 11.9, 5 27.9 / 23.5 / 17.5 / 11.9; final 6 27.1 / 22.7 / 15.6 / 11.6, 7 27.0 / 22.7 /
16.3 / 11.5 yd (run 1690 pull 5: 27.7 / 23.3 / 18.2 yd). Pull 1's encounter events (`encounter-events-1.txt`): stand
(tank 35, tank_taunt 3, melee 241, ranged 370, healer 236, rim 71), soak 12, tank_swap 6, walk_out 4, priority_mark 7;
the per-second rates of the `encounter` events (stand, stand_sample, move) are the same in pulls 1-3.

Pulls 2 and 3 were slower (275.7 s, 311.4 s) on the intermediate bases. The policy data is equal field by field, so the
encounter layer decides the same; to separate the base from the change, pulls 4-7 ran the same `bots` tip without
(4, 5) and with (6, 7) the loader: 254.1 / 245.0 s against 245.3 / 258.7 s, all inside 241.8-265.5 s. Pulls 2 and 3 are
not explained here: their damage dealers' active time fell broadly (pull 3: Marksmanship 63.5%, Outlaw 58.2%,
Windwalker 60.3% against 93.0 / 79.8 / 82.3% in pull 1) on bases that lacked run 57; Restless Amani damage does not
explain them (16.5M, 29.7M, 42.4M in pulls 1-3 against 50.0M / 48.2M in the faster baseline pulls, `amani-share-<n>.txt`).

The Twin Fangs, The Coiled Altar and Ula'tek are checked by the dump match only.

## Slice database note
The rebases put `bots` migrations with the same date id under this item's migration (renumbered 26 -> 27 -> 28). The
slice database had applied the earlier number, so the migration preflight refused the newer `bots` file; the slice's
own `updates` row of this item was deleted (slice DB only) so the files applied in the order live will see, and the
boot applied `2026_12_09_28_characters_bot_encounter_guides.sql` through the updater (`acceptance.check`).

## Files
`the-venomous-abyss.guide`, `dungeon-guide-encounters.patch`, `dump-*.txt`, `wing1-k[a-g].stage`, `release-*.stage`,
`acceptance.check` and `.out`; per pull n = 1..7: `pull-encounter-<n>.txt|json` (`telemetry encounter <n> --wcl`),
`pull-notes-<n>.txt` (run 32's `pull_notes.py`), `tactic-counts-<n>.txt` (run 1690's `tactic_counts.py`),
`no-spot-encounter-<n>.txt` (run 53's `no_spot.py`), `amani-share-<n>.txt` (run 51's `amani_share.py`);
`encounter-events-1.txt`; RAW-WINDOWS.md.
