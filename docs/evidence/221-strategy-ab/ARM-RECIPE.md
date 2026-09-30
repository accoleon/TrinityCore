# ARM-RECIPE — item 221 A/B: the party tank's `native` vs `voidspark` (Stormwind Stockade, map 34)

Slice `strategyab221`, branch `slice/strategyab221` (worktree `stacks/strategyab221/tree`), binary
`TrinityCore rev. ef730357f27d 2026-09-29 20:02:58 -0700 (bots branch)` — the rev the live image
runs. Server-side only: **no client, no input injection**. Every command below is the verbatim one
that was run; nothing is re-derived.

## 0. What is being compared

The party is 5 bots, fixed; the **only** difference between the arms is the tank's strategy:

| | arm A | arm B |
|---|---|---|
| tank's strategy | `native` (the config default) | `voidspark` (per-bot override) |
| how it is set | `.bots strategy Trailbot auto` | `.bots strategy Trailbot voidspark` |
| where it is recorded | `characters.character_bot_rotation.strategy` = `''` | `characters.character_bot_rotation.strategy` = `'voidspark'` |

`voidspark` has `bot_rotation` rows for **exactly one spec: 73 (Protection Warrior)** — verified:

```
SELECT strategy, spec_id, COUNT(*) FROM bot_rotation GROUP BY strategy, spec_id;
-- native    ... 52 spec ids ...
-- voidspark 73  24
```

The tank seat respecs the seated bot to the class's tank spec (`BotRotationMgr::ApplyRoleSpec` ->
`GetRoleSpec`), so a **warrior** in the tank seat plays spec 73 and `voidspark` resolves for it.
`voidspark` is refused ("compiles no ladder ... it would leave the bot auto-attacking only") for any
other spec — which is why the roster below is 4 warriors + 1 paladin and nothing else that can tank.

## 1. The roster (identical in both arms)

`characters` rows, guid order (the pool and the seat fit are in guid order —
`BotLfgMgr::QueueParty` iterates `BotMgr::GetBotInfos()`, a `std::map<ObjectGuid,...>`):

| guid | name | class | level | seat (from the run's own log) |
|---|---|---|---|---|
| 6 | `Trailbot` | warrior (1) | 30 | **Tank** — `Bot 'Trailbot' role Tank (spec protection, shield tank yes) set` |
| 11 | `Hadrian` | paladin (2) | 28 | Healer — `Bot 'Hadrian' role Healer (spec holy, shield tank yes) set` |
| 24 | `Kuthbert` | warrior (1) | 26 | Dps |
| 27 | `Thibault` | warrior (1) | 26 | Dps |
| 31 | `Jeremiah` | warrior (1) | 28 | Dps |

`Trailbot` takes the tank seat because it has the **lowest guid of any tank-capable candidate**
(guid 6 is the lowest row in the whole roster); the party therefore cannot drift to a non-warrior
tank, which would make arm B a false null. No other warrior in the roster is in the Stockade's level
band *and* below guid 6, and the only other tank-capable classes (paladin `Hadrian` 28, monk `Nolen`
20, DH `Havoctest` 60) are either out of band or above guid 11 — the pool below contains exactly one
of them, and it is seated as the healer.

```sql
-- characters DB, before the boot
UPDATE character_bot_roster SET enabled = 0;
UPDATE character_bot_roster SET enabled = 1 WHERE guid IN (6, 11, 24, 27, 31);
```

## 2. The key set (`stacks/strategyab221/configs/worldserver.conf`)

Set (the rest of the conf is the slice default, i.e. the live values):

```
Bot.AutoLogin.Min = 5
Bot.AutoLogin.Max = 5
Bot.Dungeon.Enabled = 1
Bot.Dungeon.QueueWithoutPlayer = 1
Bot.Dungeon.DungeonId = 12          # LFGDungeons 12 = Stormwind Stockade, MapID 34
Bot.Dungeon.PartySize = 5
Bot.Dungeon.MaxLevelDelta = 3
Bot.Dungeon.MaxPackSize = 5         # the live value
Bot.ChromieTime.Expansion = "cata"
Bot.Rotation.Strategy = native      # the config default = arm A; arm B overrides per bot
```

`DungeonId 12` level band: `LFGDungeons 12 -> ContentTuningID 215 -> ContentTuning.MinLevel 10,
MaxLevel 30`, so **every bot must be level 10-30** (the roster above is 26-30). In the all-bot queue
(`QueueWithoutPlayer = 1`) that band and the Chromie era are the *only* candidate gates — the
`Bot.Dungeon.MaxLevelDelta` gate belongs to the human-fill path
(`BotLfgMgr::CandidateLevelFits`) and is not applied here.

## 3. Boot + era (every run, both arms)

The era gate refuses until each bot carries the timeline (`Bot 'X' is not a dungeon-queue candidate
for dungeon 12: a Chromie Time timeline outside its era.` -> `Only 0/5 bots could be seated`); the
conf half of `Bot.ChromieTime.Expansion` is skipped for a bot that already carries one, so the
per-bot call is mandatory:

```
# console (one attach carries all five lines)
.bots chromietime Trailbot cata
.bots chromietime Hadrian cata
.bots chromietime Kuthbert cata
.bots chromietime Thibault cata
.bots chromietime Jeremiah cata
```

`cata` = record 5; the client ships no record whose own era is classic (item 241 §5). The party
queues itself as soon as the last one lands (`Bot 'X' queued for dungeon 12 as Tank|Healer|Dps`).

## 4. Per-run reset (identical state, both arms)

```
# 1. flush the character rows (trustworthy DB reads)
console: saveall
# 2. drop the run's LFG/group state so the party re-forms instead of resuming
mysql: DELETE FROM lfg_data; DELETE FROM groups; DELETE FROM group_member;   -- characters
# 3. restart the stack: fresh instance, fresh party, and the log appender (mode `w`)
#    TRUNCATES logs/worldserver/Server.log   ->  the log file IS the run's raw window
wow_stack op=down ; wow_stack op=up
# 4. then section 3 again, then the arm's strategy line (section 5)
```

Nothing else is reset: no character, item, spec or rotation row is touched, so gear, level, spec
and inventory carry over identically into both arms. (The one asymmetry the shape cannot remove:
the second arm's runs inherit the loot of the first arm's runs; it is stated as such in the
evidence.)

## 5. The arm's strategy line (the only difference)

```
# arm A
.bots strategy Trailbot auto          # -> "Bot 'Trailbot' strategy set to 'auto (native)'."
# arm B
.bots strategy Trailbot voidspark     # -> "Bot 'Trailbot' strategy set to 'voidspark'."
```

**Assertion before measuring** (both the stored row and the live resolution):

```
.bots strategy Trailbot               # "Bot 'Trailbot' strategy: <native|voidspark> (per-bot override|config default)"
                                      # + "policy: ceiling config, wait <config|0 ms>; tank held no, peel taunt <yes|no>, out-of-melee ladder <no|yes>"
mysql: SELECT guid, spec_id, strategy FROM character_bot_rotation;   -- characters
```

* arm A must print `native` with `peel taunt yes, out-of-melee ladder no`;
* arm B must print `voidspark` with `peel taunt no, out-of-melee ladder yes`, and the bot's own log
  lines must carry the resolved strategy tag, e.g. `Bot 'Trailbot' [voidspark] ...`
  (`BotRotationMgr` tags the out-of-melee/peel lines with the strategy it resolved).
* If arm B resolves to `native`, **stop**: that is the coverage finding, not a measurement error.

## 6. The measurement window

Every run: **150 s from the run's own `pull 1 of the run` line**, or the run's `instance run:` summary
line if it arrives first (the summary is then quoted verbatim). One rule, both arms. The appender
carries **no timestamp field**, so wall-clock comes from `runwatch.sh`, which timestamps each
progress line as it appears in the growing log.

```
stacks/strategyab221/runwatch.sh stacks/strategyab221/logs/worldserver/Server.log 300
```

## 7. The counts (raw commands, run against the run's own log window)

```
grep -c 'pull [0-9]\+ of the run'          <log>   # pulls
grep -c 'kill [0-9]\+ of the run'          <log>   # kills
grep -c 'death [0-9]\+ of the run'         <log>   # deaths
grep -c 'wipe [0-9]\+ of the run'          <log>   # wipes
grep -c 'holds its swing'                  <log>   # ceiling holds
grep -c 'resumes attacking'                <log>   # ceiling resumes
grep -o "threat holder: '[A-Za-z]*'"       <log> | sort | uniq -c   # who holds threat
grep 'instance run:'                       <log>   # the run summary, verbatim
grep 'walks the party to guide step'       <log> | tail -1          # guide cursor
```

**Not measurable from the log**: damage taken, DPS, per-unit threat totals. The log's own threat
lines give a *ratio* (one bot's threat as a % of another's) and the holder's name, never an absolute
total; there is no damage line at all (`grep -c -i damage logs/worldserver/Server.log` matches
equipment repairs and two spell-script warnings, nothing else). The proxies are therefore the
ceiling lines (holds/resumes + holder) and the deaths.
