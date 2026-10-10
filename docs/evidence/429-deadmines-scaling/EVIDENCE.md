# 429-deadmines-scaling — Deadmines/Scarlet Halls/Scholomance normal creatures scale to the party

Slice `slice-429fix`, branch `slice/slice-429fix`, worktree `stacks/active/slice-429fix/tree`
(from `bots` @ `30c3befcef`, cherry-picked `hold/slice-429` @ `3ce6259418`).

Two changes:

1. **SQL** `sql/updates/world/master/2026_10_09_02_world_classic_dungeon_creature_content_tuning.sql`
   (id from `wow-sql-migration next`; `check` verdict `ok`). For every creature spawned on map 36
   (Deadmines), 1001 (Scarlet Halls) or 1007 (Scholomance) whose difficulty-1
   `creature_template_difficulty` row carries the fixed tuning 1199/1185/1187, it materializes the
   DifficultyID 2 row from the DifficultyID 1 row (INSERT IGNORE — Heroic keeps today's tuning) and
   repoints DifficultyID 1 to the LFG tuning 202 (Deadmines) / 210 (Scarlet Halls) / 212
   (Scholomance). Idempotent.
2. **C++** `src/server/game/Entities/Unit/Unit.cpp` — the item-150 `Bot '…' DIED` line already
   widened by `3ce6259418` (killer + killer max hp + bot max hp) is extended with the killer's level
   **for the victim**, `attacker->GetLevelForTarget(victim)`, next to its base level.

## 0. Why (item 429's core investigation, verbatim numbers)

`creature_template_difficulty` difficulty 1 is the normal-dungeon row the finder seats
(`LFGDungeons.DifficultyID = 1`); 1199 is a fixed band (`MinLevel == MaxLevel == 35`) and with a
Chromie-Time viewer redirects 1199 -> 1958 = **level 93** (`CONFIG_EXPANSION 11`, `MAX_LEVEL 90 + 3`).
The finder advertises 202 -> 1902 `[7..81]`, so before the fix a level-16 party met level-35 mobs
(and a Chromie-Time client drew 93). After the fix, difficulty 1 is 202/210/212, which redirect to
1902 `{7,81}` / 1903 `{10,81}` / 1905 `{15,81}` under `flags[0] = 1`.

## 1. Row counts, before (live DB, read-only) and after (slice DB, updater-applied)

`entries` = `COUNT(DISTINCT creature_template_difficulty.Entry)`, `spawns` = `COUNT(*)` over the
`creature` join. Difficulty 1, old tunings (live = before; slice = after, empty = fixed):

```
LIVE (before)  map 36   CT 1199  31 entries / 186 spawns
               map 1001 CT 1185  21 entries / 154 spawns
               map 1007 CT 1187  27 entries / 248 spawns
SLICE (after)  map 36   CT 1199  (none)
               map 1001 CT 1185  (none)
               map 1007 CT 1187  (none)
```

Difficulty 1, new tunings — slice count minus the live baseline equals the migrated entries
(map 36: 52 − 21 = +31; map 1001: 28 − 7 = +21; map 1007: 28 − 1 = +27):

```
LIVE (before)  map 36   CT 202   21 entries / 116 spawns
               map 1001 CT 210    7 entries /  51 spawns
               map 1007 CT 212    1 entries /   1 spawns
SLICE (after)  map 36   CT 202   52 entries / 302 spawns
               map 1001 CT 210   28 entries / 205 spawns
               map 1007 CT 212   28 entries / 249 spawns
```

The materialized Heroic rows (difficulty 2, old tunings) — entries that already carried an explicit
difficulty-2 row (Scarlet Halls CT 1186, 28 entries) kept it, as the `INSERT IGNORE` intends:

```
SLICE  map 36   CT 1199  31 entries
       map 1007 CT 1187  27 entries
```

The per-entry proof, entry 48229 `Kobold Digger`:

```
48229  0  202
48229  1  202      <- was 1199 (fixed level 35)
48229  2  1199     <- materialized, Heroic keeps the old tuning
```

The updater applied the file (the `updates` row the worldserver itself wrote):

```
2026_10_09_02_world_classic_dungeon_creature_content_tuning.sql
```

`wow-sql-migration check --tree stacks/active/slice-429fix/tree --stack slice-429fix --db world`:

```
world files=192 applied=191 pending=1 newest=2026_10_09_01_world_tradingpost_delves.sql
verdict: ok
```

## 2. The party (5 bots, Chromie Time `cata` = record 5 / mask 0x9)

Roster enabled set: `Trailbot` warrior 20, `Hadrian` paladin 21, `Nolen` monk 21, `Sparky` mage 18,
`Quiver` hunter 17 — `levels` and `chromieTimeExpansionId = 5` written in the slice's `characters`
DB while the worldserver was stopped. The instrument:
`Bot.Debug.CombatMetrics = 1`, `Bot.Dungeon.QueueWithoutPlayer = 1`, `Bot.Dungeon.DungeonId = 6`
in the slice's git-ignored `configs/bots.d/bots.conf`.

```
Bot combat metrics on (Bot.Debug.CombatMetrics = 1): every hit through Unit::DealDamage for a dungeon run's party, one threat block per enemy every 15 s, one summary per run at its end
```

## 3. The DIED line carries the killer's level FOR the victim (acceptance a)

Run A (`/tmp/slice-429fix-run-A-Bots.log`, a 2-bot Deadmines run, binary `3ce6259418`+), Trailbot
(level 20) killed by the entrance `Kobold Digger` — base level **30** (the CT-202 cap),
level-for-victim **20**, i.e. the bot's own level, not 35/93:

```
Bot 'Trailbot' DIED: killer 'Kobold Digger' (entry 48229, level 30, level for victim 20, max hp 4379), bot max hp 6255, map 36 at (-172.5, -413.3, 60.6) (instance)
```

## 4. Kills progress past the entrance

Run B (the 4-member run in the slice log at write time) — the run's own kill counter and the
combatmetrics threat blocks, both on map 36:

```
Bot 'Hadrian' cleared the pack, moving to the next: 7 creature(s) killed in the run so far (28 pull(s), 0 death(s))
```

```
killed 'Shattered Hand Assassin' (entry 46890) in the dungeon run - kill 4 of the run
killed 'Slinky Sharpshiv' (entry 46906) in the dungeon run - kill 5 of the run
killed 'Mayhem Reaper Prototype' (entry 46903) in the dungeon run - kill 6 of the run
killed 'Mayhem Reaper Prototype' (entry 46903) in the dungeon run - kill 7 of the run
```

```
combatmetrics threat: enemy 'Shattered Hand Assassin' (entry 46890, guid 132) holder 'Hadrian' (guid 11) [native]; totals: 'Hadrian' (guid 11) [native] 3431.9
combatmetrics threat: enemy 'Shattered Hand Assassin' (entry 46890, guid 135) holder 'Hadrian' (guid 11) [native]; totals: 'Hadrian' (guid 11) [native] 193.9
```

## 5. `.bots scaling` shows Kobold Digger at the bot's level (acceptance b)

Last console call, after the logs were copied out. `Kobold Digger` (entry 48229) spawn tuning 202
now resolves to 1902 `[7..81]` and lands on level 17 = the viewer's level:

```
Creature 'Kobold Digger' (entry 48229, guid Creature-0-1-36-0-48229-000000001C): spawn level 30, content tuning 202 of the spawn, and per viewer:
  'Sparky' level 18, Chromie Time cata (record 5, mask 0x9), flags[0] 1, sees the spawn: yes, attacking it: no
    spawn tuning 202 -> viewer tuning 1902, band [7..81] -> level 17, hp x0.369, dmg x0.372, armor x0.787, base kill XP 89
  block for 'Sparky' (25 bytes): 02 00 00 3b 01 11 00 00 00 11 00 00 00 07 00 00 00 51 00 00 00 00 00 00 00 
    decoded: Level 17, EffectiveLevel 17, ScalingLevelMin 7, ScalingLevelMax 81, ScalingLevelDelta 0
  'Quiver' level 17, Chromie Time cata (record 5, mask 0x9), flags[0] 1, sees the spawn: yes, attacking it: no
    spawn tuning 202 -> viewer tuning 1902, band [7..81] -> level 17, hp x0.369, dmg x0.372, armor x0.787, base kill XP 100
  block for 'Quiver' (25 bytes): 02 00 00 3b 01 11 00 00 00 11 00 00 00 07 00 00 00 51 00 00 00 00 00 00 00 
    decoded: Level 17, EffectiveLevel 17, ScalingLevelMin 7, ScalingLevelMax 81, ScalingLevelDelta 0
```

## 6. Raw windows

`stacks/evidence-archive-2026-10-10/docs/evidence/429-deadmines-scaling/` (`run-A-*.log`,
`run-B-*.log`, `RAW-WINDOWS.md` with md5s). The slice's `logs/worldserver/Bots.log` is the live
record at write time.
