# Item 344 (engine half) - the pointer selections read their arguments

Branch `slice/pointerargs344b` (base `bots` @ `fcc06ab50c`), continued on
`slice/pointerargs344c` (base `slice/pointerargs344b`).

## Commits

* `ebe6b36646` — "BotRotation: item 344 - the pointer selections read their arguments"
  (the six selector bodies + `GATES[]` arity 1 + the migration).
* `59cb8aa760` — "docs(evidence): item 344 engine half - ..." (evidence).
* this branch adds the A/B section and the `self_dispellable`/`target_dispellable` fix.

## What changed (engine)

`src/server/game/Bots/BotRotationMgr.cpp`:

* `GATES[]`: `kick_target`, `dispel_candidate`, `self_dispellable`, `target_dispellable`
  now carry arity 1 (their bodies read `Args[0]`).
* `GateValue` bodies:
  * `kick_target(pvp, range)`: reads the pvp flag and range; in pvp, scans the nearest
    enemy player that `IsPartyHealer` answers for, in range, interruptible
    (`EnemyCountCheck` + `Trinity::UnitListSearcher` + `Cell::VisitGridObjects`); falls back to
    `ctx.UnitFor(TargetKind::Kick)`.
  * `untaunted_enemy(range)`: reads `Args[0]` (default 30) and filters `ResolvePeelTarget`
    by `bot->IsWithinDistInMap(attacker, range)`.
  * `dispel_candidate(type)`: bare keeps the any-debuff pick; with an argument, the first
    member carrying a HARMFUL debuff of that core `DispelType` (reuses `HasDebuffOfType`).
  * `dead_member(map_id)` / `dead_member_priority(map_id)`: read the map filter;
    priority picks tank -> healer -> rest.
  * `lowest_hp_on_map(map_id, role, range)`: reads `Args[0]` as the map id and passes it
    through `TargetSource::LowestHpOnMapFiltered`.
  * `self_dispellable(type)` / `target_dispellable(type)`: read the argument and filter with
    `HasDebuffOfType` (the helper `HasDispellableDebuff` stays, still used by
    `ResolvePeelTarget`/`PartyHealTarget`).
* Migration `sql/updates/characters/master/2026_10_06_02_characters_bot_rotation_pointer_selection_args.sql`
  (236623 bytes; md5 `c81483e9d69e6e2bdb052014baef42c2`, byte-identical to
  `build/rotation/344-voidspark-pointer-args.sql`).

## The `self_dispellable` / `target_dispellable` finding (the premise's own residual)

The published tree carries **84 argument-carrying calls** the six-selector enumeration missed:

```
self_dispellable(1)  x28   self_dispellable(2)  x16
self_dispellable(3)  x13   self_dispellable(4)  x18      -> 75
target_dispellable(1) x5   target_dispellable(9) x4      -> 9
```

and `grep` confirms **zero bare forms** (`grep -E "self_dispellable\(\)|target_dispellable\(\)"`
over `bot_rotations_dsl/` is empty). Both bodies ignored the argument (`HasDispellableDebuff`,
any type). The family's semantics

```cpp
self_dispellable(DispelType t)   { ... a.is_harmful && a.dispel_type == t ... }
target_dispellable(DispelType t) { ... same, over target_auras ... }
```

are a 1:1 match with `HasDebuffOfType(Unit*, DispelType)` (`!info->IsPositive() && info->Dispel ==
type`), and the numbering is the core's (`1` magic, `2` curse, `3` disease, `4` poison, `9` enrage).
No republish and no migration: the text already carried the arguments.

## Build

```
=== Building (incremental, -j28) ===
[ 75%] Building CXX object src/server/game/CMakeFiles/game.dir/Bots/BotRotationMgr.cpp.o
[100%] Linking CXX executable ../../../bin/Release/bin/worldserver
[100%] Built target worldserver
build: 5s
worldserver: deployed to wow-pointerargs344c-worldserver (51M)
=== Restarting wow-pointerargs344c-worldserver ===
wow-pointerargs344c-worldserver ready again after 11s
```

## Boot: the ladder load line (and the 84 calls passing a declared minimum of 1)

`logs/worldserver/Bots.log`:

```
Bot rotation manager strategy 'voidspark': 1046 step(s) over 39 spec(s) - ceiling config, wait 0 ms; tank held no, out-of-melee ladder yes
Bot rotation manager loaded 2 strategy(ies), 91 spec ladder(s), 1629 step(s), 13 class default(s); 91 DSL ladder(s) of 1716 rule(s) and 0 refused; default strategy 'native'
```

`0 refused` — no ladder was dropped, so every argument-carrying call (including the 84
`*_dispellable(N)`) passes the new declared minimum.

## Vocabulary guard (home tooling, against this worktree)

```
$ python3 tools/rotation-dsl/dslcheck.py --check-engine \
    stacks/active/pointerargs344c/tree/src/server/game/Bots/BotRotationMgr.cpp
check-engine: arity declared on 28 of 130 gate(s)
check-engine: stacks/active/pointerargs344c/tree/src/server/game/Bots/BotRotationMgr.cpp - the declared vocabulary agrees
```

(28 arity rows; before this change 26 — `self_dispellable` and `target_dispellable` are the two
new ones.)

## Migration applied (live updater row + content)

```
SELECT name FROM updates WHERE name LIKE '%pointer_selection_args%';
2026_10_06_02_characters_bot_rotation_pointer_selection_args.sql

SELECT COUNT(*) FROM bot_rotation_strategies WHERE name='voidspark';         -> 40
  ladder LIKE '%-> cast 116705 kick_target(%'                                -> 3
  ladder LIKE '%-> cast 8921 enemy_without_my_aura(8921, 40)%'               -> 1
  ladder LIKE '%kick_target(%'                                               -> 37
  ladder LIKE '%dispel_candidate(%'                                          -> 5
  ladder LIKE '%dead_member_priority(%'                                      -> 8
  ladder LIKE '%lowest_hp_on_map(%'                                          -> 11
  ladder LIKE '%untaunted_enemy(%'                                           -> 3
```

## Behaviour probe (4a, `enemy_without_my_aura` radius) — A/B could NOT be made to differ

Spot: the single isolated spawn of a `Vicious Ember Worg` in the slice's world DB
(guid 9003911 at `(-8359.73, -2378, 197.771)` map 0; the only neighbours in the DB clone are
guid 9003912 at 36.2 yd and guid 9003913 at 38 yd; nothing within 10 yd).

Probe ladder (spec 64 of the slice's local `voidspark` row; the bot is Everard, frost mage):

```
when victim and ready(122) -> cast 122 victim
when in_combat and target_aura(122) and enemy_without_my_aura(122, R) -> cast 30455 enemy_without_my_aura(122, R)
```

`target_aura(122)` confines rule 2 to the Frost Nova root window, during which every hostile
within the 12 yd nova radius carries aura 122 — so the only possible pick is a hostile beyond it.

* **ARM A, `R = 10`**, `bots teleport Everard -8359.73 -2378 197.771 0`, 75 s window:
  `grep -c 30455` over `Bots.log` = **0**; `spell 122 landed on 'Black Wyrmkin'` = 1 → the gate
  found no candidate within 10 yd.
* **ARM B, `R = 40`**, same bot, same spot, same ladder except `10` -> `40`, 80 s window:
  `grep -c 30455` = **0**; `spell 122 landed on 'Black Wyrmkin'` = 1 → the gate found no candidate
  within 40 yd either.

The two arms therefore did **not** differ: at this spot the runtime world has no hostile in the
10–40 yd band at all (the DB clone's two far worgs are not present at runtime — the creature the
bot actually fights there is a `Black Wyrmkin`, not the cloned worg), so ARM B had nothing to pick
and produced no attempt. This is a staging blocker, not a difference.

Supporting (earlier slice, only indicative): with a rung whose candidate could not be the victim,
the gate returned a unit and the cast was refused `SPELL_FAILED_LINE_OF_SIGHT` — i.e. a unit other
than the adjacent victim — but the refused cast does not name it, so it is not an A/B either.

Not run: 4b (`dispel_candidate` type), 4c (`dead_member_priority`), 4d (`kick_target` pvp).

## Behaviour probe, the radius read — R=1 vs R=10 at the Dustbelcher camp (`pointerargs344d`)

Slice `pointerargs344d`, worktree based on `slice/pointerargs344c` (rev `3d70bb8feb`); banner of the
binary that produced the lines below:

```
TrinityCore rev. 3d70bb8feb9f 2026-10-06 19:39:52 -0700 (slice/pointerargs344d branch) (Linux, x86_64, Release, Static)
```

Probe bot **Everard** (guid 10, class 8 mage, level 42). Pinned with
`.bots strategy Everard voidspark`, `.bots goal Everard none` (so it does not walk its guide route
away) and `.bots teleport Everard -7140.7 -2414.9 240.6 0` (map 0). `Bot.AutoLogin.Min/Max` raised
`2` -> `4` in the slice's `configs/bots.d/bots.conf`, or the pool parks the third bot (Everard) again
([`BotPoolMgr::Reconcile`](../../../src/server/game/Bots/BotPoolMgr.cpp): the desired set is the first
`TargetOnline()` enabled bots in guid order). `Bot.Rotation.Debug = 1` for the ladder-line citations.
The rung was written into `characters.bot_rotation_strategies` (`name='voidspark'`, `spec_id=64`) and
reloaded by a worldserver restart.

Runtime spawns at the spot (world DB `creature`, distance from `(-7140.7, -2414.9)`):

| entry | name | dist |
|---|---|---|
| 2717 | Dustbelcher Mauler | **0.0** |
| 2718 | Dustbelcher Shaman | 8.8 |
| 2110 | Black Rat | 12.4 |
| 2717 | Dustbelcher Mauler | 13.9 |
| 2717 | Dustbelcher Mauler | 22.5 |
| 2718 | Dustbelcher Shaman | 35.4 |

### Three premise defects (each is why the ticket's exact recipe cannot decide the question)

1. **`2136` does not exist in this client.** `wow_db2 get Spell --id 2136` -> *no row*; the rotation
   loader says so verbatim:
   ```
   Bot 'Everard' cannot learn rotation spell 2136: unknown spell
   ```
   `ready(2136)` is then 0 forever (`G_Ready` returns 0 when `sSpellMgr->GetSpellInfo` is null), so
   the ticket's rung can never fire at any radius. Pass 1's own spell **30455** (Ice Lance, instant)
   was used instead — structurally the same rung.
2. **`ready(<spell>)` carries the GCD clause and suppresses the rung.** With the ticket's guard the
   rung is silent at *both* radii; the engine names the blocker:
   ```
   Bot 'Everard' [voidspark] rotation spell 30455 not cast: gate 'gcd' refused it (SpellHistory::HasGlobalCooldown); site BotRotationMgr.cpp:5131
   ```
3. **The `(0, 1]` band is NOT empty at this spot: the melee victim stands on the bot.** With the
   guard's `ready` removed, R=1 fires fourteen times, every one on the 0-yard victim — the ticket's
   "R=1 must be silent" holds only while the Nova aura is up, and the aura is down for ~22 s of each
   30 s.

### Arms (all counts are `grep -c` over one window of `Bots.log`)

| rung | R | `spell 30455` lines | targets | `122 landed` | window |
|---|---|---|---|---|---|
| `when in_combat and ready(30455) -> cast 30455 enemy_without_my_aura(122, R)` | 1 | **0** | – | 2 | 90 s |
| same (ticket's form) | 40 | **0** | – | 0 | 90 s |
| `when in_combat -> cast 30455 enemy_without_my_aura(122, R)` | 1 | 14 | Mauler 14, Shaman 0 | 1 | 60 s + 70 s |
| same | **10** | 17 | Mauler 12, **Shaman 5** | 2 | 70 s |
| same | 40 | 8 | Mauler 2, **Shaman 6** | 0 | 45 s |
| `... and target_aura(122) and ...` (window-guarded) | 1 | **0** | – | 1 | 90 s |
| same (window-guarded) | 40 | **0** | – | 1 | 90 s |

Raw lines, no-guard arms (verbatim `Bots.log`):

```
# R = 1 (two windows, 14 casts; every one the 0-yard Mauler)
Bot 'Everard' [voidspark] rotation cast spell 30455 on 'Dustbelcher Mauler' (ladder line 2)
Bot 'Everard' [voidspark] rotation spell 30455 not cast: gate 'gcd' refused it (SpellHistory::HasGlobalCooldown); site BotRotationMgr.cpp:5131
Bot 'Everard' [voidspark] rotation cast spell 30455 on 'Dustbelcher Mauler' (ladder line 2)
... (×13 more, all 'Dustbelcher Mauler')

# R = 10 (17 casts)
Bot 'Everard' [voidspark] rotation cast spell 30455 on 'Dustbelcher Shaman' (ladder line 2)
Bot 'Everard' [voidspark] rotation spell 30455 not cast: gate 'gcd' refused it (SpellHistory::HasGlobalCooldown); site BotRotationMgr.cpp:5131
Bot 'Everard' [voidspark] rotation cast spell 30455 on 'Dustbelcher Shaman' (ladder line 2)
Bot 'Everard' [voidspark] rotation cast spell 30455 on 'Dustbelcher Shaman' (ladder line 2)
Bot 'Everard' [voidspark] rotation cast spell 30455 on 'Dustbelcher Shaman' (ladder line 2)
Bot 'Everard' [voidspark] rotation cast spell 30455 on 'Dustbelcher Shaman' (ladder line 2)
... (×12 more on 'Dustbelcher Mauler')

# R = 40 (8 casts)
Bot 'Everard' [voidspark] rotation spell 30455 not cast: gate 'gcd' refused it (SpellHistory::HasGlobalCooldown); site BotRotationMgr.cpp:5131
Bot 'Everard' [voidspark] rotation cast spell 30455 on 'Dustbelcher Shaman' (ladder line 2)
Bot 'Everard' [voidspark] rotation cast spell 30455 on 'Dustbelcher Shaman' (ladder line 2)
Bot 'Everard' [voidspark] rotation cast spell 30455 on 'Dustbelcher Mauler' (ladder line 2)
... (×4 more, Shaman ×4 / Mauler ×1)
```

In-combat evidence for the silent arms (so the silence cannot be blamed on an idle bot), e.g. the
window-guarded R=1 window:

```
Bot 'Everard' [voidspark] rotation cast spell 122 on 'Dustbelcher Mauler' (ladder line 1)
Bot 'Everard' [spacing] retreats from 'Dustbelcher Mauler' (entry 2717): it is 0.0 yd away and on the bot, which fights from range (20-25 yd)
Bot 'Everard' rotation cast verified: spell 122 landed on 'Dustbelcher Mauler' (hp 5248 -> 5248, aura applied); site BotRotationMgr.cpp:5176
Bot 'Everard' DIED: killer 'Dustbelcher Mauler' (entry 2717, level 30), map 0 at (-7113.5, -2397.2, 241.6)
```

### Verdict: the radius **is** read

The same gate reaches a different set of units at different radii. At **R=1** it never reached the
~9-yard `Dustbelcher Shaman` in 14 samples — every pick was the unit inside 1 yard (the melee
victim); at **R=10** it reached the Shaman in 5 of 17 and at **R=40** in 6 of 8. The far Shaman spawn
is 35.4 yd away, so a Shaman pick at R=10 must be the near one (8.8 yd), which R=1's 1-yard scan
cannot touch. The pre-344 engine scanned a **fixed** `AOE_COUNT_RANGE` (10 yd) — i.e. exactly the
R=10 behaviour — so R=1's exclusion of the 8.8-yard Shaman while R=10 includes it is the flip that
proves the argument is read:

```cpp
case G_EnemyWithoutMyAura:
{
    uint32 const aura = uint32(EvalNumber(*node.Args[0], ctx, element));
    // Roadmap item 344: read the search radius the rung carries. It used to be the
    // fixed `AOE_COUNT_RANGE` set through `Set::AliveNearbyEnemies` ...
    float const range = node.Args.size() > 1
        ? float(EvalNumber(*node.Args[1], ctx, element)) : AOE_COUNT_RANGE;
    return Value::Unit_(FindEnemyWithoutAura(bot, aura, range));
}
```

and `FindEnemyWithoutAura` -> `Cell::VisitGridObjects(bot, searcher, range)`.

The ticket's **count** oracle however is not stageable at this spot: with the melee victim inside
1 yard the R=1 gate is never empty, so both radii attempt (and with the ticket's `ready()` guard both
are silent). The decisive signal is the *reachable target identity* (R=1 excludes the 8.8-yard
Shaman), not the presence/absence of a cast.

Pass 1's recorded fact, next to it: pass 1 at this same spot (`-7140.7, -2414.9, 240.6`) recorded its
radius-10 control firing ("other hostiles within 10 yd remained candidates") and its R=40 rung
reaching the gate (`REFUSED by the core`, `SPELL_FAILED_MOVING` then `SPELL_FAILED_LINE_OF_SIGHT`) —
i.e. the <=10 yd band there is non-empty at runtime. That is what makes R=1's exclusion of the
8.8-yard Shaman (which R=10 reaches) a flip on the argument.
