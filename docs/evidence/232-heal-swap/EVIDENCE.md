# healswap232 — the heal swap policy (roadmap item 232)

Slice `healswap232`, branch `slice/healswap232`, worktree `stacks/healswap232/tree`, binary
`TrinityCore rev. 0b45b463fb42+ 2026-09-29 22:47:34 -0700 (slice/healswap232 branch)` (the `+` is
this change). Server-side only, no client. The instrument is the bot rotation's own log plus the
debug decline line the policy emits.

## 1. What was built

`BotRotationMgr.cpp` / `BotRotationMgr.h` / `worldserver.conf.dist` (no other file touched):

* a pre-loop block, `BotRotationMgr::TryHealSwap(bot, now)`, called at the top of `UpdateBot`
  **before** the `UNIT_STATE_CASTING` early-return (that return is what otherwise freezes the healer
  on its original target for the whole cast). When it fires it cancels the in-flight cast with
  `bot->InterruptNonMeleeSpells(false, cancelledId, false)`, so the ordinary ladder runs on in the
  same tick and re-aims;
* two per-bot state fields, `_lastSwapCastId` (`Spell::m_castId`, so one cast instance is cancelled
  at most once) and `_nextSwapMs` (earliest next cancel);
* two namespace helpers: `InFlightHealCast` (the bot's own heal in `SPELL_STATE_PREPARING` with a
  cast time - a channel and an instant are not this) and `NextLadderHeal` (the rung the ladder would
  next use on a member, evaluated with the same decisive gates the loop uses);

The negative case, and where each half lives:

| negative | where it is enforced |
|---|---|
| never swap into a cast-time heal | `NextLadderHeal` + `replacement->CalcCastTime() > 0 \|\| IsChanneled()` |
| never below the floor | `cast->GetRemainingCastTime() < Bot.Heal.SwapFloorMs` |
| never twice for one cast | `_lastSwapCastId[bot] == cast->m_castId` |
| never chain cancels | `now < _nextSwapMs[bot]` (`Bot.Heal.SwapIntervalMs`) |
| never onto a covered member | the party scan skips `IsHealInFlightOn(bot, member)` |
| only while in a run | instanceable map + `IsPartyHealer` + `Bot.Heal.Enabled` |

Keys, shipped defaults (`worldserver.conf.dist`, documented there in full):

```
Bot.Heal.SwapEnabled  = 0      # off until the A/B
Bot.Heal.SwapFloorMs  = 1000   # remaining cast time that must be left
Bot.Heal.SwapDeltaPct = 30     # percentage points below the in-flight cast's target
Bot.Heal.SwapIntervalMs = 1500 # minimum gap between two cancels
```

The swap line carries the four things the brief names plus the two the negatives need to be
checkable from the log — the cast instance and the gap since the last cancel:

```
Bot 'Morlune' swaps its heal mid-cast (cast <castId>): '<new>' at N% is at least <delta>% below
'<old>' at M%, so it cancels spell <id> with R.R s left and re-aims with instant spell <id>
(T ms since its last cancel)
```

## 2. Boot clean (acceptance bullet 3)

```
$ head -1 logs/worldserver/Server.log
TrinityCore rev. 0b45b463fb42+ 2026-09-29 22:47:34 -0700 (slice/healswap232 branch) (Linux, ...
$ grep -c "Missing name"            logs/worldserver/Server.log   -> 0
$ grep -c "Missing name Bot.Heal"   logs/worldserver/Server.log   -> 0
$ grep -ci "assertion|SIGSEGV"      logs/worldserver/Server.log   -> 0
$ docker inspect wow-healswap232-worldserver -> RestartCount=0 status=running exit=0
```

## 3. Fixture (an all-bot Stockade run)

`Bot.Dungeon.QueueWithoutPlayer = 1`, `Bot.Dungeon.DungeonId = 12`; the self-queue seats the pool
(level-band/era gates: every bot was put on the Cata timeline, `chromieTimeExpansionId = 5`), the
finder teleports all five (`Result: 0`), and `Bot.Dungeon.Goal.Enabled = 1` drives the run.

Party (tank-leader first, so the healer follows the tank - item 262's lag is otherwise what zeroes a
healer's output): **Trailbot** prot warrior 30 (Tank, Leader), **Morlune** discipline priest 37
(Healer), **Everard** mage 41, **Dallin** rogue 10, **Quiver** hunter 17 (Dps).

Note the healer must be one of the three specs whose `native` ladder carries a heal rung (65/256/257):
`Bot rotation: healer spec 'mistweaver' ... its 'native' ladder (9 step(s)) has no heal rung` fires
for 264/270/105/1468 in this slice, so a mistweaver/shaman/druid/evoker healer heals nothing at all.

## 4. Run A — `Bot.Heal.SwapEnabled = 0` (the shipped default)

`stacks/healswap232/evidence-assets/runA2.log` (the whole window from the container start):

```
$ grep -c "heals '"                 runA2.log -> 28
$ grep -c "swaps its heal"          runA2.log -> 0
$ grep -c "in the dungeon run - kill" runA2.log -> 28
$ grep -c "DIED"                    runA2.log -> 3
$ grep -c "rotation spell 2061"     runA2.log -> 5      # cast-time Flash Heal casts
```

Verbatim lines (the run casts heals, including a cast-time one, and swaps nothing):

```
Bot 'Morlune' heals 'Everard' with rotation spell 17 (band 85%; it is the lowest-health member; 1 member(s) below the band; 'Everard' at 41%)
Bot 'Morlune' heals 'Trailbot' with rotation spell 2061 (band 60%; it is the party's tank; 2 member(s) below the band; 'Trailbot' at 92%)
Bot 'Morlune' heals 'Trailbot' with rotation spell 139 (band 90%; it is the party's tank; 1 member(s) below the band; 'Trailbot' at 87%)
```

With the key off the block returns on its first line, so this run is also the "healing behaviour is
otherwise unchanged" half: it is the same binary, the same conf and the same party as §5.

## 5. Run B — `SwapEnabled = 1`, floor 700 ms, delta 5 points, interval 1500 ms

`stacks/healswap232/evidence-assets/runB.log`, with `Bot.Rotation.Debug = 1`:

```
$ grep -c "swaps its heal" runB.log -> 0
$ grep -c "heals '"        runB.log -> 4
```

**The positive case is NOT demonstrated.** The policy did run and did see the window it exists for -
the decline line proves both that a cast-time heal was in flight and which gate held:

```
Bot 'Morlune' heal swap: it casts heal 2061 at 'Morlune' (39%), but no member is 5 point(s) or more
below that (1 not that far down, 2 out of range, 0 already covered) - the cast is kept
```

So in this fixture the blocker is **`Bot.Heal.Range` (30 yd), not the policy**: the party is strung
out (`Bot 'Trailbot': the run's party is strung out - 'Quiver' is 30 yd back, 4 of 5 member(s) within
30 yd`), so the members that *are* far enough below the cast target are outside the scan and the cast
is (correctly) kept. Across the wider delta-5 window before the last build the same shape held
(`heals 27, swaps 0`, `rotation cast spell 2061 -> 4`, and the tank-first cast
`Bot 'Morlune' heals 'Trailbot' with rotation spell 2061 (band 60%; it is the party's tank; 2
member(s) below the band; 'Trailbot' at 80%)` with no swap line). Next lever, in order: keep the hurt
member inside `Bot.Heal.Range` (a party that holds together - item 262's follow bug is why the
healer's own party drifts), or a dungeon whose trash does not spread the party. The delta knob alone
does not fix it: at 5 points the scan already reports "1 not that far down" next to "2 out of range".

## 6. What the policy cannot see (stated, not hidden)

* **Channels are not swappable.** `InFlightHealCast` requires `SPELL_STATE_PREPARING` and
  `GetCastTime() > 0`, so a discipline priest's Penance (47540, seen live as
  `rotation cast spell 47540`) is left alone - the brief's "cast-time heal" and its floor are about
  a cast, and cancelling a channel trades a partially-delivered stream for nothing.
* **The delta is measured against the in-flight cast's target, and the selector heals the neediest
  (tank first, then lowest).** A swap therefore needs the cast target to be *not* the neediest - i.e.
  the tank-first pick - while a lower member is inside the range and already carries both instant
  auras (otherwise the instant rungs fire first and there is no cast-time window at all). Measured in
  this fixture: 4 of 28 picks in run A were tank-first, and only ~1 in 5 heals is a cast-time one.
* **The instant-only guard mirrors the loop's decisive gates, not all of them.** `NextLadderHeal`
  checks the target-side band, the aura-missing gate, the power gate, cooldown/GCD, range and line of
  sight. The compiled healer rows carry no other non-neutral gate (README of
  `2026_09_27_00_characters_bot_rotation_healer.sql`: only `target_hp_max`, `target_aura_missing`),
  and every healer ladder is authored instant-first with its cast-time rungs last
  (`HEALER_STEPS` in `tools/rotation-compiler/compile_rotations.py`), which is what makes the rung
  the guard returns the rung the loop picks. A future row with a caster-side gate the guard does not
  mirror (`self_hp_max`, `min_range`, `pile_targets`) could in principle make the loop pick an
  earlier rung; the guard would then have refused the swap, and a swap that does not fire is the
  conservative outcome.
* The bot's *own* health is not a swap target: the scan skips `member == bot`, so "the healer is
  dying mid-cast" does not re-aim onto the healer (the `Self` rungs are the ladder's business).
* Nothing here measures whether a swap *helps* - that is the A/B item 207 left open, and with the
  policy shipped off this slice changes no shipped behaviour.
