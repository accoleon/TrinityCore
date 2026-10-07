# Item 352 — the interrupt timing/pacing band

Slice `i352pace`, branch `slice/i352pace` (base `bots` `66fe0b98f00a`).
`IsCastingInterruptible(Unit*, Unit*)` in `src/server/game/Bots/BotRotationMgr.cpp` gained a time
band on top of its existing state/`CanBeInterrupted` test:

* skip a cast with less than `BOT_INTERRUPT_MIN_REMAINING_MS` (350) left — the kick would land after it;
* skip a cast with more than `BOT_INTERRUPT_MAX_REMAINING_MS + (guid_counter * 2654435761) % 800`
  left — the per-bot cap decorrelates a group's kicks so they stagger.

Engine-only; no DSL/gate/SQL/config change. The family's interrupt-rank schedule is not here (no rank
source — roadmap item 355).

## Setup

`Bot.Rotation.Debug = 1`, `Logger.spells=2,Console Server`, `Logger.bots=2,Console Server Bots`,
`Appender.Server` flags = 1 (timestamp) — all existing keys, measurement-only slice config.
Three warriors (Trailbot guid 6 spec 73, Furybot guid 7 spec 72, Levelbot guid 9 spec 72), all
`.bots strategy <bot> voidspark`, teleported to the Dustbelcher camp (`-7140.7, -2414.9, 240.6`,
map 0); `Dustbelcher Shaman` (entry 2718) `Lightning Bolt` 9532, `SpellCastTimes` 14 = **3000 ms**,
fired at its victim every 3400–4700 ms. The encounter is the same in both arms.

The probe (`interrupt-band probe: victim 2718 bot '<name>' remaining <N> ms`) is a temporary
diagnostic in `IsCastingInterruptible`, logged at the point the function returns true — present in
BOTH arms so the only behavioural difference is the band. It is NOT in the committed source.

## Result — `remaining` at the decision (≡ latency = 3000 − remaining)

Arm B (base logic + probe, no band) — Trailbot only, 15 decisions:

| remaining | 3000 | 2990 | 2970 | 2960 | 2790 | 2598 | 2549 | 2180 | 1681 | 1543 | 1470 | 1362 | 1269 | 759 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| latency   |   0  |  10  |  30  |  40  | 210  | 402  | 451  | 820  |1319  |1457  |1530  |1638  |1731  |2241 |

Arm P (band + probe) — Trailbot + Levelbot, 25 decisions, **every latency ≥ 1609 ms**:

| bot | remaining values (ms) |
|---|---|
| Trailbot (guid 6, cap 1366) | 1360, 1352, 1301, 1291, 1291, 1274, 1229, 1201, 1190, 1183, 1180, 1091, 838, 436 |
| Levelbot (guid 9, cap 1449) | 1391, 1361, 1361, 1331, 1331, 1310, 1291, 1275, 1272, 1162, 1161, 938 |

`(guid * 2654435761) % 800`: Trailbot 6→166 → cap **1366** (max observed remaining 1362, under it);
Furybot 7→727 → cap **1927** (no decision this window); Levelbot 9→249 → cap **1449** — its decision
at remaining **1391** is *above* Trailbot's 1366, so a single shared cap cannot explain the two bots:
the per-bot jitter is real.

Arm B decided as early as **0–40 ms** into the cast (remaining 3000/2990/2970/2960) and up to 2241 ms
in (cooldown/target gating); arm P never decided before **1609 ms**. That is the band.

## Raw lines (verbatim excerpts)

Arm B:
```
2026-10-07_06:17:19 Spell::prepare: spell id 9532 source 2718 caster 2718 customCastFlags 0 mask 2
2026-10-07_06:17:19 interrupt-band probe: victim 2718 bot 'Trailbot' remaining 2970 ms
2026-10-07_06:17:19 Bot 'Trailbot' [voidspark] rotation cast spell 6552 on 'Dustbelcher Shaman' (ladder line 13)
2026-10-07_06:17:25 interrupt-band probe: victim 2718 bot 'Trailbot' remaining 2990 ms
2026-10-07_06:17:25 Bot 'Trailbot' [voidspark] rotation cast spell 107570 on 'Dustbelcher Shaman' (ladder line 15)
2026-10-07_06:17:45 interrupt-band probe: victim 2718 bot 'Trailbot' remaining 759 ms
```

Arm P:
```
2026-10-07_06:19:38 interrupt-band probe: victim 2718 bot 'Trailbot' remaining 1360 ms
2026-10-07_06:19:38 Spell::prepare: spell id 6552 source 0 caster 0 customCastFlags 0 mask 2
2026-10-07_06:19:38 Bot 'Trailbot' [voidspark] rotation cast spell 6552 on 'Dustbelcher Shaman' (ladder line 13)
2026-10-07_06:19:45 interrupt-band probe: victim 2718 bot 'Levelbot' remaining 1331 ms
2026-10-07_06:19:45 Bot 'Levelbot' [voidspark] rotation cast spell 6552 on 'Dustbelcher Shaman' (ladder line 13)
2026-10-07_06:20:39 interrupt-band probe: victim 2718 bot 'Trailbot' remaining 1301 ms
2026-10-07_06:20:45 interrupt-band probe: victim 2718 bot 'Levelbot' remaining 1275 ms
```

Boot (both arms): `Bot rotation manager loaded 2 strategy(ies), 91 spec ladder(s), 1680 step(s), 13
class default(s); 91 DSL ladder(s) of 1769 rule(s) and 0 refused; default strategy 'native'`.

Kicks cast: arm B 6× Pummel 6552 + 3× Storm Bolt 107570; arm P 11× Pummel + 5× Storm Bolt. Both are
`kick_target`-gated rungs (ladder lines 13 and 15). `cc_target` (`FindCcTarget`) was not staged: no
warrior ladder carries it in this window.

The band was exercised via `kick_target`; `interruptible_caster`'s other consumers
(`UnitFor(TargetKind::Interruptible)` for `G_InterruptibleCaster`, `FindCastingEnemyHealer`) share the
same predicate and compile/load unchanged (`0 refused` at boot).
