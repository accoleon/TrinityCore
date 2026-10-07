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
