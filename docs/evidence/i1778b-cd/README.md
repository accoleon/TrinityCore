# Raid healing cooldown sequence plan: Nek'zali (3470) and The Twin Fangs (3421), raid finder wing 3316

Five concurrent 25-player raid copies per run (125 bots online), one pull of each boss per copy.

- baseline: rev eb2a7eec36 (tank split + Combat.heal.window / cooldown_used), roster suffixes qa-qe
- after: rev 12e622ff99 (baseline + sequence plan, planned externals, assigned_group_cooldown rows), roster sa-se
- a41421ce8c (the fix of the after run's duplicate order, below) is built, committed, and not measured

Per-pull detail: `baseline/pulls.txt`, `after/pulls.txt` (and `.json`). Unit tests: `unit-tests.txt`.

| boss | run | kills | kill median s | windows | covered >=1 | >=2 | lowest health median | deaths (excl. Vile Flood) | Vile Flood deaths | tank low median | non-tank low median | plan rows | no outcome |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Nek'zali | baseline | 5/5 | 192.9 | 29 | 16 (55.2%) | 1 | 69.9 | 0 | 0 | 75.7 | 39.8 | 0 | 0 |
| Nek'zali | after | 5/5 | 194.4 | 26 | 9 (34.6%) | 5 | 69.4 | 0 | 0 | 82.1 | 53.3 | 26 | 0 |
| Twin Fangs | baseline | 5/5 | 268.8 | 18 | 4 (22.2%) | 3 | 60.0 | 1 | 18 | 50.9 | 0 | 0 | 0 |
| Twin Fangs | after | 5/5 | 271.5 | 10 | 7 (70.0%) | 0 | 60.0 | 0 | 9 | 76.4 | 41 | 21 | 0 |

Worldserver `Update time diff`: 1 at the end of each run (`server info`).

## Plan rows (after)

Nek'zali: reasons pull 5, new_window 21; outcomes fired 10, replanned (new_window) 8, cancelled (pull_end) 8.
Twin Fangs: reasons pull 10, new_window 11; outcomes fired 21.
The after build closed a planned row as `cancelled order_cooldown` when PlanCooldowns gave the same window a
second order in the tick the planned order was issued (refused: cooldown) while the planned order fired;
`cd_pulls.py` reads the window's fired order row as the outcome (`fired (order row)`).

## Why Nek'zali fails

All five windows with 2 group cooldowns are window 2 (Possession Barrage 1292034, 34-40 s): the planned
Tranquility for Ignition's guide rule (1285681, 28-40 s after the cast) fired at about 30 s, and Power Word:
Barrier came from the reactive guide window of 1285681: the planned entry was closed `cancelled` by the duplicate
order's refusal, and the reactive suppression skips cancelled entries (BotRotationMgrCooldownOrders.cpp, the
RaidCooldownWindows loop). a41421ce8c removes the duplicate and reads the fired order as the outcome.
Possession Barrage and Hungering Pyre (Echo of Jawae) are the largest Nek'zali windows and have no
bot_boss_event_cast row the plan reads, so the plan does not cover them.
