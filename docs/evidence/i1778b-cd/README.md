# Raid healing cooldown sequence plan: Nek'zali (3470) and The Twin Fangs (3421), raid finder wing 3316

Five concurrent 25-player raid copies per run (125 bots online), one pull of each boss per copy.

- baseline: rev eb2a7eec36 (tank split + Combat.heal.window / cooldown_used), roster suffixes qa-qe
- after: rev 12e622ff99 (baseline + sequence plan, planned externals, assigned_group_cooldown rows), roster sa-se
- after2: rev 9cd04e90a3 (7fd4357d2d + Fire takes the order the in-cast outcome marked), roster ta-te, stage files
  `wing-t.stage` + `lowgear-t.stage` (same Restoration Druid / Beast Mastery / Arms / Balance gear provision as before),
  every other bot logged out first (`logout-s.stage`, `bots logout Botwarrior`): 125 online
- a2d96bad34 (overlapping windows take one cooldown, below) is built, unit-tested, and not measured

Per-pull detail: `baseline/pulls.txt`, `after/pulls.txt`, `after2/pulls.txt` (and `.json`). Unit tests: `unit-tests.txt`.

| boss | run | kills | kill median s | windows | covered >=1 | >=2 | lowest health median | deaths (excl. Vile Flood) | Vile Flood deaths | tank low median | non-tank low median | plan rows | no outcome |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Nek'zali | baseline | 5/5 | 192.9 | 29 | 16 (55.2%) | 1 | 69.9 | 0 | 0 | 75.7 | 39.8 | 0 | 0 |
| Nek'zali | after | 5/5 | 194.4 | 26 | 9 (34.6%) | 5 | 69.4 | 0 | 0 | 82.1 | 53.3 | 26 | 0 |
| Nek'zali | after2 | 5/5 | 190.4 | 26 | 12 (46.2%) | 5 | 64.8 | 0 | 0 | 70.2 | 50.3 | 43 | 0 |
| Twin Fangs | baseline | 5/5 | 268.8 | 18 | 4 (22.2%) | 3 | 60.0 | 1 | 18 | 50.9 | 0 | 0 | 0 |
| Twin Fangs | after | 5/5 | 271.5 | 10 | 7 (70.0%) | 0 | 60.0 | 0 | 9 | 76.4 | 41 | 21 | 0 |
| Twin Fangs | after2 | 5/5 | 299.7 | 22 | 12 (54.5%) | 0 | 50.0 | 1 | 24 | 53.9 | 0 | 34 | 0 |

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

## Own casts and order states (cd_pulls.py, all three runs)

Own (unordered) group raid cooldown casts in kills / ordered ones:

| boss | baseline | after | after2 |
|---|---|---|---|
| Nek'zali | 3 own (Tranquility 1, Aura Mastery 1, Barrier 1) / 14 | 0 / 20 | 3 own (Aura Mastery 2, Barrier 1) / 17 |
| Twin Fangs | 8 own (Aura Mastery 3, Barrier 2, Tranquility 3) / 0 | 0 / 21 | 2 own (Tranquility 1, Aura Mastery 1) / 25 |

Group cooldown order last states (kind group_cooldown, by driver):

| boss | run | raid_cooldown | group_deadly | own records |
|---|---|---|---|---|
| Nek'zali | baseline | landed 14 | - | fired{own} 3 |
| Nek'zali | after | landed 10, missed{no_outcome} 10, refused{cooldown} 10 | - | - |
| Nek'zali | after2 | landed 17 | - | fired{own} 3 |
| Twin Fangs | baseline | - | - | fired{own} 8 |
| Twin Fangs | after | landed 3, missed{no_outcome} 18, refused{cooldown} 21 | cancelled{window_closed} 1 | - |
| Twin Fangs | after2 | landed 25, refused{busy} 2 | cancelled{window_closed} 2 | fired{own} 2 |

Twin Fangs windows without Vile Flood (1294605): baseline 14, 0 covered, low median 64.8; after 9, 7, 61; after2 17, 12, 63.8.

## missed{no_outcome} in the after run

All 28 (Tranquility 16, Aura Mastery 10, Power Word: Barrier 2) were bookkeeping, not missed casts. Each had a second
order of the same bot, spell and window (the reactive order and the planned one, issued in one tick), and both were
accepted. The aura applied inside the cast call: `Lane::Outcome` marked the bot's latest accepted order (the planned one,
`OutcomeSeen`), then `Lane::Fire` fired the bot's first unfired order of the spell (the reactive one). The marked order
was refused{cooldown} on the next executor tick, and the fired one closed missed{no_outcome} after OutcomeMs 2500.
Every missed Tranquility's caster healed 11-32 raid members with 157982 within 9 s of the fire. Every missed Aura
Mastery has its `cast_verified` row. a41421ce8c removes the duplicate order. 9cd04e90a3 makes `Fire` take the
order the outcome marked (unit test "a bot holding two accepted orders of one spell lands the one its outcome
marked"). after2: 0 missed{no_outcome}, 0 refused{cooldown}.

## after2: why Nek'zali still fails

- 4 of the 5 windows with 2 group cooldowns are window 2, Possession Barrage, 34-40 s: Power Word: Barrier (planned on
  event 4's new 1292034 row, eta 28 s, fired at about 26.5 s) and Tranquility (planned on Ignition's guide rule
  1285681, eta 31 s, fired at about 29.7 s). These are two upcoming windows in the same seconds, so each got a row. The
  fifth (td, window 4 Hungering Pyre) has an own Aura Mastery beside an ordered Tranquility. a2d96bad34: a window that
  overlaps a planned row's window, or that row's cooldown's effect, gets no row of its own (unit test "overlapping
  windows take one cooldown"). Not measured.
- The second Possession Barrage (about 181 s, after the intermission) is uncovered in all 5 pulls. The plan has no
  event 4 row after the intermission: the later rows are all 1299673 (event 10). An Aura Mastery planned on 1299673
  fired at about 170 s into no measured window.
