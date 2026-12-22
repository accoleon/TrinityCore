# i1903ew: offline review of the combined tree (item 1903)

Reviewed: `git diff 75e66390504...9ac5fad7b0e -- src contrib sql` (without the generated SQL), read against its callers and
the DB2 files. No party was staged. The two fixes are on `slice/i1903ew`, on top of 9ac5fad7b0e.

## Findings

### Fixed

1. `src/server/game/Bots/BotCooldownPlanner.cpp:389` (`BotCooldownPlan::ProjectWindows`), b5820da4eb8. A window met at full
   health before the pull's first raid damage was `Fresh` whatever its damage. A fresh window gets no raid cooldown from the
   plan, the open-window order, the reactive window or the healers' own rows until a member is at 25% health. Input: members
   with 1000 health, a first window of 1200 damage on each and no healing learned: the raid dies with every raid cooldown
   ready. It reaches every raid and party boss with a learned opening window. Now fresh only when the damage is below the
   health plus the healing received while the window runs. The Hoardmonger's first Ravenous Bellow (1.69-2.06M learned, survived in
   every pull, `../i1903dj/README.md`) is meant to stay fresh; the member health it is compared with was not read here, so
   the party check has to show its `cooldown_plan` row `what=fresh`. Test: `[botcooldownplan]` "A window met at full health
   is held through only when the members outlive it".
2. `contrib/bots/rotations/native/103_feral.dsl:51`, f9219b12ce4. One branch copied the damage potion rule of
   `_shared/trinkets.dsl` into the Feral rotation, another added `not potion_waits_for_lust` to the shared rule. A Feral so
   drank its potion in the fight the party holds its raid haste through, and had none at the haste. The rotation SQL is
   regenerated.

### Left, with the reason

3. `sql/updates/world/master/2026_12_21_15_world_den_of_nalorakk_hit_sizes.sql:20` and
   `2026_12_21_10_world_den_of_nalorakk_second_stretch.sql:74`: the off hand of The Hoardmonger 241812 and Ruthless Totemcaller
   245143 is on `creature_template`, so normal and heroic get it too, while only difficulties 8 and 23 had `DamageModifier`
   lowered for it (difficulty 0 stays 1). An off-hand swing is half a main-hand one and the 1000 to 2000 ms change keeps the
   main hand's damage a second, so their melee damage there rises by about half. No normal or heroic reference to size it
   with; The Hoardmonger belongs to i1903ev.
4. `src/server/game/Bots/BotPrepOrders.cpp:733` (`HealersHold`), older than these branches: `HealerHoldSinceMs` is cleared
   only when the hold is asked while a member fights. A hold cut off by an attack, with the next ask more than 45 s after it
   began, gives up at once: the healers get no time to drink. `BotDungeonPrepRules::HoldLapsed` is the rule for it. Healers belong to i1903es.
5. `src/server/game/Bots/BotPrepOrdersPrePull.cpp:94`, older than these branches: `PrePull.Done` is never cleared, so a second
   attempt at a boss that keeps its GUID after a wipe has no countdown and no openers.
6. `sql/updates/characters/master/2026_11_28_02_characters_bot_hazard_creature.sql` drops and rebuilds
   `bot_hazard_creature_reach`; if it alone changes later, the row 244696 of `2026_12_21_03` is lost (noted in `../i1903ea/README.md`).

## Suspicions that the code or DB2 refutes

| suspicion | read |
|---|---|
| a player's own cast passes the casting lock when its spell has `SPELL_ATTR2_DO_NOT_REPORT_SPELL_FAILURE` (`Spell.cpp:6001`) | of the class spells in DB2 only 22482 (Blade Flurry's strike, never cast by hand) has the attribute |
| a crafted item whose crafted stat slots come from a bonus list has its other stats changed (`Item.cpp:2464`) | no `ItemBonus` row of type 2 gives stat 24 or 25 |
| the partial last tick makes auras tick that never did | one spell of 13409 has a period above its duration: 1215488 |
| `SPELL_EFFECT_HEALTH_LEECH` loses its heal | none of its 306 spells also has `SPELL_EFFECT_HEAL` |
| a group's second run inherits the haste schedule, gate or preparation state | `EndRun` drops the controller with its last run; preparation and gate state are erased with the run |
| `potion_waits_for_lust` stays set | no schedule in a raid; elsewhere evaluated at most once a second in a fight |

## Read and found sound

1. Core: aura refresh and rolling carry, tick counts and their readers, creature miss chance (uncontrolled creatures against
   players only), avoidance, Rage per swing, critical healing, health leech, Stagger, the potion cooldown reset at the
   keystone's start, the boss minion rule.
2. Bots outside a keystone: the entry, conjure, entry quest, gather, healer and pre-pull holds are bounded. The human leash is
   bounded unless `Bot.Dungeon.HumanLeashWaitSeconds` is 0. A gate gives up after 15 minutes, or 120 s without progress. No
   guide or route: no walk-in countdown, no gate. No healer: the healer hold waits only for missing raid buffs, 45 s a pull. A raid waits while more than half of its healers are not ready.
3. Between branches: orders of the gate, preparation and shelter lanes close when their run is gone; a kick's walk releases its claim.
4. Cost, from the code and not measured: the kick lane reads each fighting party's enemies 10 times a second (one lock and
   map lookup each), about 9000 reads a second for 60 fighting parties of five and ten enemies. `defensive_held` returns
   before any work with no raid damage window known. The conjure object search is two grid searches per bot update, only
   before a run's first pull, as before. The self-heal tally takes one global lock per heal, in instances only.
5. SQL: only this project's files. See the checks for the second application.

Read only in part: `BotGatherCapacity.cpp`, `BotStageMgr.cpp` (GM staging), `BotShelterPlan.cpp`.

## Checks (f9219b12ce4)

| check | result |
|---|---|
| `./dev-loop.sh --stack i1903ew --force` | builds, boots, running revision f9219b12ce4a |
| `tests/run-offline-tests.sh`, new work directory | 719352 assertions in 408 cases pass |
| `wow-sql-migration check --tree ... --stack i1903ew` | verdict ok, 0 pending |
| 10 world and 6 characters files applied a second time by the updater (a comment line added, then reverted) | `CHECKSUM TABLE` of 25 tables unchanged. Not in it: `2026_11_14_02`, `2026_12_18_02` |
| `DBErrors.log`, four boots of this slice (the first is bots 75e663905045) | the same but for GUIDs in `couldn't load path`, and one line at a shutdown (22:45:42 UTC): `[1213] Deadlock found`, the shutdown's `UPDATE characters SET online = 0` against a bot's logout save. The logs of slices i1903ea and i1903dw have the same `[1213]` message; its statements were not read there |
| `did not pass Validate()` lines, the same four boots | the same 53 spells and scripts |
| `rotation-dsl-tree`, `dslcheck-pool`, `dslcheck-siblings`, `dslview-kits` | pass |
| `compile_dsl.py --verify-migrations` / `--check-spells` | 54 rows / 13 no-owner findings, as before |

## Only a running party can show

- That the first Ravenous Bellow is still `fresh`, and the raid cooldowns go to the second.
- The Feral's potion landing with the raid haste.
- Melee damage of The Hoardmonger and the Totemcallers on normal and heroic.
- The world update time with hundreds of bots; the numbers above are counts, not timings.
