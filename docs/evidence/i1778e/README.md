# Group cooldown gate holds while a group cooldown's effect runs (Nek'zali 3470, The Twin Fangs 3421)

Builds: base = bots 3747106a46; after = slice/i1778e 43906ef1da (`BotRotationMgrCooldownOrders.cpp`: `CooldownOrderGate`
returns true while `board.EffectRunning(party, now)`; the reactive `PlanCooldowns` snapshot marks every cooldown a
planned row holds (`HoldsOwnCooldowns`) not ready). Built with `./dev-loop.sh --stack i1778e` at each switch (the base
by detaching the worktree to 3747106a46). Slice config `Bot.Raid.Enabled = 1` + `reload config`.

Four waves of five concurrent raid finder raids of wing 3316 (Nek'zali, then The Twin Fangs), 125 bots online, Botwarrior
absent (`bots logout Botwarrior`: no such character in this slice; the 3 default pool bots Agdem, Vpdkrune, Vpdkrunf were
logged out before wave 1, online count read 0 before and 125 after each stage): base wave 1 (`ma-me`), after wave 2
(`na-ne`), base wave 3 (`oa-oe`), after wave 4 (`pa-pe`). Stages `wing-<w>.stage` + `lowgear-<w>.stage`, logout
`logout-<w>.stage` before each rebuild (`scripts/gen_waves.py` over the x wave's block of `i1778b-cd/wing-x.stage` /
`lowgear-x.stage`). `Update time diff: 1` at the end of wave 1. Per wave and pooled: `base/pulls-wave{1,3}.txt`,
`base/pulls.txt`, `after/pulls-wave{2,4}.txt`, `after/pulls.txt` (and `.json`), `spent-off-plan.txt`,
`compare-base-after.txt` (its CHECK lines are the 1778b acceptance, not this run's). Unit tests: `unit-tests.txt`
(`[botcooldownplan]` 75 assertions / 11 cases, whole suite 1535 / 119 pass). Raw: `RAW-WINDOWS.md`.

| boss | build | kills | kill median s | windows | covered | >=2 | window low median | low median excl. Vile Flood | deaths excl. VF | VF deaths | tank low median (waves) | non-tank low median (waves) | own / ordered raid cd casts |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Nek'zali | base | 10/10 | 191.2 | 50 | 38 (76.0%) | 0 | 65.8 | 65.8 | 0 | 0 | 77.5 (77.8, 77.0) | 48.6 (54.9, 42.0) | 4 / 39 |
| Nek'zali | after | 10/10 | 190.2 | 48 | 35 (72.9%) | 0 | 66.3 | 66.3 | 0 | 0 | 79.9 (80.9, 78.9) | 55.2 (53.4, 59.0) | 5 / 37 |
| Twin Fangs | base | 8/10 (wipes: wave 1 i5 792 s, wave 3 i12 796 s; wave 3 i14 killed at 793 s) | 295.2 | 85 | 31 (36.5%) | 5 | 52.3 | 55.0 | 53 | 61 | 48.1 (48.8, 47.5) | 0 (0, 0) | 12 / 28 |
| Twin Fangs | after | 10/10 | 289.7 | 87 | 38 (43.7%) | 3 | 54.0 | 55.8 | 1 | 30 | 48.0 (50.2, 46.4) | 0 (0, 0) | 13 / 34 |

Plan outcomes (rows; every entry reached one; 0 group cooldown orders missed{no_outcome} in after, 3 in base Twin Fangs):

| boss | build | rows | outcomes | spent_off_plan: own cast / ordered for another window / other |
|---|---|---|---|---|
| Nek'zali | base | 69 | fired 27, replanned new_window 20, cancelled window_gone 10, pull_end 8, order_busy 1, replanned spent_off_plan 3 | 0 / 3 / 0 |
| Nek'zali | after | 64 | fired 27, replanned new_window 19, cancelled window_gone 10, pull_end 8 | 0 / 0 / 0 |
| Twin Fangs | base | 54 | fired 35, replanned new_window 13, healer_died 3, cancelled order_busy 1, window_gone 1, replanned spent_off_plan 1 | 0 / 0 / 1 |
| Twin Fangs | after | 61 | fired 34, replanned new_window 16, healer_died 3, spent_off_plan 2, cancelled window_gone 3, pull_end 2, order_busy 1 | 0 / 0 / 2 |

## Acceptance (after against base): fail

- windows with 2 or more = 0: Nek'zali pass (0; base 0), Twin Fangs fail (3; base 5).
- spent_off_plan from an order for another window = 0: pass (0 / 0; base 3 / 0). The 2 "other" in Twin Fangs after are
  rows of Baehelknd / Baehelkpd's Tranquility (740) for driver 1308556 (Vile Flood) closed with eta 80.7 s / 18.4 s,
  no fired order of that spell in the 5 s before; not traced further.
- covered share no more than one window lower: Nek'zali fail (35 of 48 against 38 of 50: 72.9% against 76.0%, 3 windows
  by count), Twin Fangs pass (43.7 against 36.5).
- deaths excl. Vile Flood no higher: pass (0 / 0; 1 / 53). Kills 20/20 in after: pass.
- tank low / non-tank low no more than 3 lower: pass (79.9 / 77.5, 55.2 / 48.6; 48.0 / 48.1, 0 / 0).
- every plan row reached an outcome: pass. Unit tests: pass.

## The Twin Fangs windows with 2 group cooldowns (after: pulls 16, 38, 39)

Each is the Toxic Fumes window of 56-67 s (pull 39: 56-71 s): the planned Power Word: Barrier ordered at 56.6-57.6 s, then
the Holy Paladin's own Aura Mastery 10.1-10.9 s later (66.8 s pull 16, 66.9 s pull 38, 68.3 s pull 39). The same own Aura Mastery 10-11 s after the Barrier occurs in other
pulls (na 68.6 s, ne 68.4 s, pa 67.3 s) without being counted in the Barrier's window. The gate now holds the own Aura Mastery until
the Barrier's 10 s effect ends, and releases right after; the window (the damage span, up to 15 s) is still open, so
`cd_pulls.py` counts 2. The two cooldowns do not overlap; the change does what it says (the gate holds for the effect)
and the metric "2 cooldowns in one window" is not met while a window outlasts a cooldown's effect. Holding until the
window's end instead of the effect's end would remove them; not changed here.

## Nek'zali covered share

The 3 windows lost against base are the last Possession Barrage window (175-185 s) of after wave 2 pulls nb, nc, ne
(17 of 20 covered against 20 of 20; Hungering Pyre 9/19 against 10/20; Soulcoil Rite 8/8 both). In nb and nc the Holy
Paladin's own Aura Mastery fired at 42.0 / 41.7 s (before the window at 175 s; its 3 minute recovery ends at 222 s) and the
Barrier (1.2 s) returns at 181-182 s, after the window opens; in ne Tranquility was spent own at 109 s. That own
Aura Mastery at 42 s is outside any plan row's window and is not a cast the gate holds (no group cooldown effect ran).
The loss is not traced to the gate; one wave of five.
