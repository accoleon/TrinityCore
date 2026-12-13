# Raid cooldown plan: a healer's own cast of its planned cooldown waits for its row (Nek'zali 3470, The Twin Fangs 3421)

Builds: base = bots af16c36455; after = 11961cbb3f (936d48c33a `HoldsOwnCooldowns` + 11961cbb3f: the hold matches the row's
spell). No migration between them (the slice DB carries the same characters updates in both).

Four waves of five concurrent raid finder raids of wing 3316 (Nek'zali, then The Twin Fangs), 125 bots online, alternated:
base wave 1 (ya-ye), after wave 2 (za-ze), base wave 3 (ja-je), after wave 4 (ka-ke). Stage files `wing-<w>.stage` then
`lowgear-<w>.stage` (`make_stage.py` over the x wave's block of `i1778b-cd/wing-x.stage`; the copied `raid` line dropped),
`logout-<w>.stage` before each rebuild. Slice config: `Bot.Raid.Enabled = 1` + `reload config`. The worldserver was
rebuilt (`./dev-loop.sh --stack i1778d`) at each switch; `Update time diff` 1-2 at the end of every wave.

Per wave and pooled: `base/pulls-wave{1,3}.txt`, `base/pulls.txt`, `after/pulls-wave{2,4}.txt`, `after/pulls.txt` (and
`.json`), read with `i1778b-cd/scripts/cd_pulls.py`; `compare-base-after.txt` from `i1778b-cd/scripts/compare.py` (its
CHECK lines are the 1778b acceptance, not this run's; the acceptance below is this run's). `spent.py` splits
`replanned:spent_off_plan` by cause: `base/spent-off-plan.txt`, `after/spent-off-plan.txt`. Unit tests: `unit-tests.txt`.
The offline traces of the 1778b b10/a10 evidence: `TRACES.md`.

| boss | build | kills | kill median s | windows | covered | >=2 | window low median | low median excl. Vile Flood | deaths excl. VF | VF deaths | Soulcoil Rite deaths | tank low median (waves) | non-tank low median (waves) | own / ordered raid cd casts |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Nek'zali | base | 10/10 | 192.5 | 48 | 33 (68.8%) | 2 | 66.9 | 66.9 | 0 | 0 | 0 | 74.7 (74.6, 74.8) | 51.5 (47.4, 58.8) | 5 / 40 |
| Nek'zali | after | 10/10 | 191.6 | 50 | 34 (68.0%) | 0 | 63.5 | 63.5 | 0 | 0 | 0 | 70.8 (64.6, 78.8) | 44.2 (40.3, 49.6) | 5 / 40 |
| Twin Fangs | base | 9/10 | 286.7 | 79 | 29 (36.7%) | 3 | 54.1 | 56.1 | 24 | 44 | - | 47.1 (65.4, 33.3) | 0 (0, 0) | 16 / 24 |
| Twin Fangs | after | 10/10 | 279.3 | 82 | 30 (36.6%) | 3 | 52.5 | 53.8 | 3 | 14 | - | 50.0 (51.8, 47.7) | 0 (0, 0) | 14 / 32 |

Plan outcomes (every entry reached one; 0 group cooldown orders missed{no_outcome} in either build):

| boss | build | rows | outcomes | spent_off_plan: own cast of the planned spell / ordered cast for another window / other |
|---|---|---|---|---|
| Nek'zali | base | 67 | fired 27, replanned new_window 19, cancelled window_gone 10, pull_end 7, order_busy 1, replanned spent_off_plan 3 | 0 / 3 / 0 |
| Nek'zali | after | 67 | fired 25, replanned new_window 20, cancelled window_gone 9, pull_end 6, order_busy 1, replanned spent_off_plan 6 | 0 / 6 / 0 |
| Twin Fangs | base | 52 | fired 25, replanned new_window 8, spent_off_plan 11, healer_died 1, cancelled order_busy 4, window_gone 3 | 8 / 0 / 3 |
| Twin Fangs | after | 54 | fired 32, replanned new_window 13, healer_died 2, cancelled window_gone 3, order_busy 2, pull_end 2 | 0 / 0 / 0 |

The base's 8 own-cast closes are the defect: a Restoration Druid's or Holy Paladin's own Tranquility / Aura Mastery at
66-77 s while its row for Vile Flood (1308556, about 171 s) or 1290956 was 57-105 s ahead. The after build has none.

## Acceptance (after against base)

- 0 spent_off_plan from an own cast of the planned spell in after: pass (0 and 0; base 0 and 8).
- covered share no lower: fail by one window each (Nek'zali 68.0 < 68.8, Twin Fangs 36.6 < 36.7).
- windows with 2 or more = 0: Nek'zali pass (0; base 2), Twin Fangs fail (3; base 3).
- deaths excl. Vile Flood no higher: pass (0 / 0; 3 / 24). Kills 20/20 per build: after 20/20, base 19/20 (Twin Fangs
  pull ja-je instance 11 wiped at 410.9 s): fail on the base side.
- tank low / non-tank low no more than 3 lower: Twin Fangs pass (50.0 / 47.1; 0 / 0); Nek'zali fail (tank 70.8 / 74.7,
  -3.9; non-tank 44.2 / 51.5, -7.3; after wave 2 pull za tank 43.5).
- every plan row reached an outcome: pass. Unit tests: `[botcooldownplan]` 75 assertions / 11 cases pass, whole suite
  1535 / 119 pass; `[botheal]` names no test in this tree ("No tests ran").

## The Twin Fangs windows with 2 group cooldowns (both builds)

Every one is the window that ends at 67 s (Toxic Fumes 1294976 from 50-56 s, or Stir the Depths 1292806 58-67 s in
pull 37): the planned Power Word: Barrier (the row of 1290956, start about 58.4 s, 8 s, so it ends near 66.4 s; cast at
56.6-58.0 s) and an own Aura Mastery or Tranquility at 66.6-67.0 s (after: Aura Mastery 66.8, 67.0, 66.7; base:
Tranquility 66.6, Aura Mastery 66.8, and in pull 30 an own Aura Mastery at 52.4 s and two own Tranquility at 63.7 and 65.8 s).
The own cast comes from the reactive raid cooldown rows once the planned-window guard
(`BotRotationMgrCooldownOrders.cpp:742-748`, from the row's lead to its `EndMs`) has let go, while the Barrier (10 s)
still runs. Holding the guard to the end of the fired row's cooldown effect instead of the row's `EndMs` would hold these;
not changed in this run (waves 2 and 4 had to be the same build). Nek'zali base: 2 windows (Possession Barrage 1292034,
an ordered Tranquility and an own Aura Mastery); after: 0.

## Nek'zali: the after's spent_off_plan closes

All 6 are an ordered cast for another window: the reactive planner (`BotCooldownPlan::PlanCooldowns`) orders the healer's
cooldown for a window the plan does not hold (the Possession Barrage 1292036 whose row was re-planned onto the next
occurrence at 64 s, or the last 2 s of a kill) while the healer's planned row for the next occurrence is 22-36 s ahead.
Base has 3 of the same.
