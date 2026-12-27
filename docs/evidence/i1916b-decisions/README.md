# Processor time of the bots' decisions and of the event log's writer

Fourteen parties at +21, route `log-22980036`, first two gathers (`set.stage`), `MapUpdate.Threads = 8`, `Bot.Perf.Enable = 1`. One wave a side, 70 bots.
Base: 1f72efd8ec3 with the processor time rows (17b19800eae). Candidate: 01bef7a65b9 with `Bot.AI.IntervalMs = 25`.

**Verdict.** `ai_update` takes 40 to 49 % less processor time per bot and second in every window of play, the log's writer 55 to 67 % less.
The 40 % need `Bot.AI.IntervalMs = 25`. The key is 0 by default, and then every layer runs in every map update; that build was not measured.

| key second (window end) | ai_update, ms per bot and second | instance party | rotation | dungeon | hazard scans a map update | log writer, % of a core | dungeon maps, % of a core |
|---|---|---|---|---|---|---|---|
| 42 | 8.44 -> 4.99 (-41 %) | 3.77 -> 2.07 | 1.81 -> 1.29 | 1.74 -> 1.01 | | 0.9 -> 0.3 | 160 -> 112 |
| 107 / 105 | 17.02 -> 10.15 (-40 %) | 8.65 -> 4.46 | 5.16 -> 3.78 | 1.37 -> 0.72 | 1.2 -> 0.6 | 4.0 -> 1.8 | 306 -> 231 |
| 171 / 169 | 16.15 -> 8.91 (-45 %) | 8.17 -> 3.91 | 4.14 -> 3.03 | 1.90 -> 0.83 | 3.1 -> 0.7 | 3.4 -> 1.3 | 270 -> 197 |
| 231 / 233 | 13.57 -> 6.90 (-49 %) | 6.63 -> 2.93 | 3.08 -> 1.99 | 2.13 -> 1.07 | | 2.6 -> 1.1 | 232 -> 159 |

## Play (`tables/compare.txt`, permutation of the 14 keys a side)

Casts a minute by class: Warrior 35.7 -> 36.8, Paladin 25.4 -> 25.2, Rogue 34.9 -> 35.5, Death Knight 46.1 -> 48.3, Shaman 27.2 -> 28.6. Damage: 550 -> 561 million a key (p 0.20); Rogue 617 -> 593 thousand a second (p 0.089).
Interrupts landed a key 21.9 -> 24.5 (p 0.034). Cast time left at a step out of a hazard 964 -> 963 ms (p 0.85). Rotten Ground hits a key 1.00 -> 1.57 (p 0.44). Damage taken 40.0 -> 42.6 million (p 0.23). Second gather cleared at 181.0 -> 180.0 s (p 0.79).
Deaths 0 -> 2 (Warriors, seconds 116 and 147; p 0.47). They were not traced. The older sets of this stage had 11 in 56 keys.

## Causes

`perf` is refused, so `readers/sampler.c` was preloaded into the slice's worldserver. The slice build omits frame pointers; the profile below `BotAI::UpdateAI` is of the base code rebuilt with them (55191 samples, `tables/profile-base-ai-update.txt`).

- The maps of a dungeon update about 95 times a second, and each bot ran all combat layers in each.
- `ExprReferencesGate` and `ExprAsksGate`: 3.9 % of the whole process, in the group plans outside `ai_update`; they walked every rule's expression to look for a gate.
- `CollectShared`: 11.0 % of `ai_update`. A member over 30 yd from the first asker scanned the world anew at every question.
- `ActivePolicy`: 4.5 %, mostly one grid search of 150 yd per bot, boss entry and update.
- What stays: `Spell::prepare` 8.3 % (the cast itself); the rest is flat.
- The log: `readers/bench.cpp` replays archived rows. Without indexes it takes 1.8 s, with them 15.3 s: each bot has a place of its own in every index, so every commit writes the same pages again (`tables/log-replay.txt`).

## Changes

| commit | saving, and how it is known |
|---|---|
| 17b19800eae processor time in the rows of ten wide timers | none, the measure |
| b507f338e94 log: page cache, checkpoint at 16000 pages | replay 15.3 -> 10.0 s |
| 065b20072e2 log: one commit a second | replay 10.0 -> 6.9 s |
| 620324602c7 gate bits on the expressions | cooldown_plan 5.1 to 5.8 -> 1.2 to 1.4 % of a core (part of it is the policy search) |
| 5bcd822c86d bosses searched once a map tick | up to 4.5 % of ai_update by the profile |
| 4eecfb47126 the hazard scan of a far member kept for the tick | scans 249483 -> 60649 in the third window, together with the next one |
| 01bef7a65b9, 9477342fb09 `Bot.AI.IntervalMs` and its rule | whole updates 415000 -> 181000 a minute; the largest part, not measured alone |

## Not proved

- The saving of each decision change alone, and the candidate with the key at 0. By the profile the changes without the key save roughly a tenth of `ai_update`.
- That play is as good: one wave a side. The base wave had two server stalls (2.6 and 1.5 s, late in the keys), the candidate none, so the base is a little worse than its code.
- The base wave carried the sampler for most of the keys, the candidate none.
- How often a decision comes out as before was not counted. The nearest number: a rule walk ends in an action 7447 of 20864 times.
- Cost at 50 ms a tick, estimated from the peak window (casts constant, the rest by updates): about 5 ms per bot and second for the base code.
- A server that crashes loses up to a second of queued rows, before a quarter.
- The last commit moves the turn rule into `BotTurn.h`; the wave ran the code before it.

Checks at 9477342fb09: 1900 unit tests pass; `tidy gate` 0 new against 1f72efd8ec3 (run in two parts); `bot-state-teardown` 0 findings; boot without FATAL or Missing name.
The new cases cover the gate bits against a full walk over every rotation file and the turn rule. The shared boss list and the kept hazard scan have none: they need a map.
