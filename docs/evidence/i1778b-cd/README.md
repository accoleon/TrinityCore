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

## b10 / a10: 40fe178778 against eb2a7eec36, ten pulls of each boss per build

40fe178778: a window's weight is the expected damage on one member inside it (`BotCooldownPlan::WindowDamage`), and the
guide's raid_cooldown timing (`guide/the-venomous-abyss.guide`, compiled to
`2026_12_13_03_characters_bot_encounter_guides_venomous_abyss_raid_cooldown_timing.sql`): Soulcoil Ignition 0-9 s,
Possession Barrage 1292036 6-12 s (new), Invoke dropped, Ithraz's Submerge 1308556 9-21 s (Vile Flood, new).

Four waves of five concurrent raids (125 bots online, Botwarrior logged out, `Update time diff: 1` at the end of each),
alternated: b10 wave 1 (ua-ue), a10 wave 2 (va-ve), b10 wave 3 (wa-we), a10 wave 4 (xa-xe); stage files
`wing-<w>.stage` then `lowgear-<w>.stage`. The slice's updater only applies an id newer than the newest applied row and
drops up to 3 applied rows whose files are gone, so each switch runs a measurement-only branch:
`slice/i1778b-cd-base` / `-base-m2` (eb2a7eec36 + one file restoring Nek'zali's and The Twin Fangs' bot_boss_event_cast
rows, the seven native healer rotations of 2026_12_12_03 and the guide tables of 2026_12_11_12, ids 04 then 08) and
`slice/i1778b-cd-after-m1` / `-m2` (40fe178778 with its three characters migrations renamed to 05-07, then 09-11; no
source change). Per wave and pooled: `b10/pulls-wave{1,3}.txt`, `b10/pulls.txt`, `a10/pulls-wave{2,4}.txt`,
`a10/pulls.txt` (and `.json`); the acceptance table: `compare-b10-a10.txt`.

| boss | build | kills | kill median s | windows | covered >=1 | >=2 | low median | low median excl. Vile Flood | deaths excl. VF | VF deaths | tank low median (waves) | non-tank low median (waves) | own / ordered | plan rows | no outcome |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Nek'zali | b10 | 10/10 | 192.3 | 46 | 29 (63.0%) | 0 | 66.8 | 66.8 | 0 | 0 | 75.3 (74.8, 76.9) | 45.7 (56.7, 44.8) | 3 / 31 | 0 | 0 |
| Nek'zali | a10 | 10/10 | 197.2 | 51 | 34 (66.7%) | 1 | 66.9 | 66.9 | 1 | 0 | 74.8 (75.8, 74.2) | 54.0 (56.3, 53.9) | 3 / 39 | 72 | 0 |
| Twin Fangs | b10 | 9/10 | 281.1 | 37 | 12 (32.4%) | 6 | 59.5 | 68.9 | 16 | 58 | 53.2 (53.0, 54.8) | 0.0 (0, 0) | 22 / 0 | 0 | 0 |
| Twin Fangs | a10 | 10/10 | 276.4 | 31 | 21 (67.7%) | 0 | 58.2 | 64.5 | 5 | 34 | 45.5 (47.0, 39.1) | 0.0 (4.8, 0) | 2 / 44 | 74 | 0 |

Vile Flood windows covered: b10 8 of 8 (own casts), a10 7 of 8 (planned rows). Group cooldown order last states:
Nek'zali b10 landed 30, fired{own} 4; a10 landed 39, fired{own} 3, refused{busy} 1. Twin Fangs b10 fired{own} 21; a10
landed 44, refused{busy} 3, group_deadly cancelled{window_closed} 2, refused{dead} 1, fired{own} 2. Plan outcomes a10:
Nek'zali fired 29, replanned new_window 21, cancelled window_gone 9, pull_end 10, replanned spent_off_plan 2,
cancelled order_busy 1; Twin Fangs fired 44, replanned new_window 17, cancelled order_busy 3, pull_end 4, window_gone 2,
replanned spent_off_plan 3, healer_died 1. 0 entries without an outcome, 0 missed{no_outcome} orders.

Acceptance (a10 against b10): fail. Nek'zali: one window with 2 group cooldowns (pull 41 vc, window 2 Hungering Pyre
83-88 s: Nahivlelnvc's own Aura Mastery at 75.0 s, whose 8 s ends as the Ritual of Awakening's guide window opens, then
Kraenellvc's reactive Tranquility at 84.0 s), and 1 death (pull 61 xc, Muvlellxc to Soulcoil Rite 1288772 at the end
of a pull whose intermission came after the second Soulcoil Ignition: Soulcoil Rite windows 129-184 s at 91-96% raid
damage). Twin Fangs: low median without Vile Flood 64.5 against 68.9 (a10 has 23 such windows, 14 covered; b10 29, 4
covered; the cause of the lower median is not traced), tank low median 45.5 against 53.2 (waves 47.0 and 39.1), and
b10's 9/10 kills (pull 59 wc wiped at 779.1 s).
