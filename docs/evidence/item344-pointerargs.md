# Item 344 (engine half) - the pointer selections read their arguments

Branch `slice/pointerargs344b`, based on `bots` @ `fcc06ab50c`.

Commit under test: `ebe6b36646` — "BotRotation: item 344 - the pointer selections read their arguments".

## What changed (engine)

`src/server/game/Bots/BotRotationMgr.cpp`:

* `GATES[]`: `kick_target` and `dispel_candidate` now carry arity 1 (their bodies read `Args[0]`).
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
    through `TargetSource::LowestHpOnMapFiltered` (new map-id parameter; `TargetKind::LowestAlly`
    passes 0 = the bot's own map).
* Migration `sql/updates/characters/master/2026_10_06_02_characters_bot_rotation_pointer_selection_args.sql`
  (236623 bytes; md5 `c81483e9d69e6e2bdb052014baef42c2`, byte-identical to
  `build/rotation/344-voidspark-pointer-args.sql`).

## Build

```
=== Building (incremental, -j28) ===
[100%] Built target worldserver
build: 2s
worldserver: unchanged
```

(The full compile of this commit ran earlier in the same slice; this forced rebuild reports the
tree already up to date.)

## Vocabulary guard (home tooling, against THIS worktree)

```
$ python3 tools/rotation-dsl/dslcheck.py --check-engine \
    stacks/active/pointerargs344b/tree/src/server/game/Bots/BotRotationMgr.cpp
check-engine: arity declared on 26 of 130 gate(s)
check-engine: stacks/active/pointerargs344b/tree/src/server/game/Bots/BotRotationMgr.cpp - the declared vocabulary agrees
```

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

No runtime refusal / unknown-gate line was found in the boot log (`grep -E 'refus|Unknown gate'`
over Server.log returned nothing), so the 39 ladders load all-or-nothing without a refusal.

## Behaviour probe (4a, `enemy_without_my_aura` radius) - AFTER-only, not fully decisive

Setup: overwrote the slice's `voidspark` spec 64 (frost mage, Everard) ladder with a two-rule probe
so the rung is reached without the native priority ladder preempting it:

```
when victim and ready(122) -> cast 122 victim
when in_combat and enemy_without_my_aura(122, 40) -> cast 30455 enemy_without_my_aura(122, 40)
```

Everard teleported onto the Dustbelcher pair at `(-7140.7, -2414.9, 240.6)` map 0 (Mauler 295455,
Shaman 295456 ~35.5 yd away, i.e. outside the old fixed 10-yd set and inside the rung's 40).

Observed (radius 40):

```
Bot 'Everard' rotation cast verified: spell 122 landed on 'Dustbelcher Mauler' (hp 5248 -> 5248, aura applied); site BotRotationMgr.cpp:5176
Bot 'Everard' [voidspark] rotation spell 30455 REFUSED by the core: SPELL_FAILED_MOVING (75) ... at site BotRotationMgr.cpp:5189 (ladder line 2)
Bot 'Everard' [voidspark] rotation spell 30455 REFUSED by the core: SPELL_FAILED_LINE_OF_SIGHT (71) ... at site BotRotationMgr.cpp:5189 (ladder line 2)
```

So the rung's rule (ladder line 2) was reached and the gate returned a unit (a cast was attempted),
and rule 1's Frost Nova landed on the victim — but the picked unit's NAME is never printed on a
refused cast, and the only landed spell (122) is the victim. The attempted 30455 was refused on
line-of-sight, i.e. the picked unit was NOT the adjacent victim.

An A/B against radius 10 was attempted (same ladder with `enemy_without_my_aura(122, 10)`): a 30455
attempt still occurred immediately (gate 'gcd' refused it), because other hostiles within 10 yd
remained candidates, so radius 10 vs 40 could not be discriminated this way.

Not run: 4b (`dispel_candidate` type), 4c (`dead_member_priority`), 4d (`kick_target` pvp / enemy
healer scan). See the report's `blockers`.
