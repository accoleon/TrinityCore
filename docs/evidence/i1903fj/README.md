# The healer on The Hoardmonger 241812 at +24 (offline)

No party was staged. Sources: 26582959 (Warcraft Logs Rq8vjW6TXLaMwYPA#1, +24, no death), the damage of seven more cached kills of +17 to +25, and 26 pulls of
i1903dj runs 8 and 9 (`RAW-WINDOWS.md`). "Lost" = replays of 1000 in which one of the four members other than the tank dies before the kill.

## Result

| our schedule at the boss health curve of | before | tank takes near mushrooms | whole-fight cooldown plan | instant heals (estimated) | tank and instants | all three |
|---|---|---|---|---|---|---|
| 26582959 +24, 237 s | 915 | 700 | 846 | 798 | 474 | **441** |
| 27596246 +25, 264 s (held out) | 952 | 736 | 922 | 862 | 516 | 468 |
| 27681167 +23, 207 s (held out) | 516 | 472 | 514 | 320 | 284 | 297 |
| 27700909 +22, 194 s (held out) | 757 | 531 | 703 | 593 | 360 | 339 |
| 22980036 +21, 204 s (held out) | 545 | 469 | 537 | 358 | 282 | 292 |

Three seeds of 1000 each (`replay.txt`, `pairs.txt`; seeds differ by up to 60).

- **The replay does not show a safe kill**: 441 of 1000 still lose a member, 356 the Feral. With the reference's healing instead of our estimate 296 are left. The healer itself dies in 164 instead of 524.
- **The instant heals' column is an estimate**, not a measurement. The two other changes alone leave 613.
- **The cooldown plan is the smallest gain**: beside the other two it saves 21 to 48 on three curves and nothing on the two short ones (10 and 13 more lost, within the seeds' spread).
- i1903fc's replay had Healing Tide Totem at 168 s; it is 120 s (section 4). "Before" is replayed with 120 s too.

## 1. The replay's model check: 592 to 110

i1903fc's check loses the healer in 592 of 1000 with the kill's own damage and healing. Steps, on the logged damage and maximum health (`model-check.txt`, `replay.txt`):

| healing model | lost |
|---|---|
| i1903fc's table: one-second steps, a second's healing booked to the health at its start | 473 |
| each heal booked to the health at its moment (0.1 s) | 364 |
| and the 4 s before a bellow read apart | 79 |
| and swings as wide as measured at each health level (2 s stretches: 63% of the mean at 5 to 30% missing, 40% at 60% and more; before 45% everywhere) | 110 (116, 101, 114) |

- **Cause.** Healing on a slightly hurt member is 139 to 266k/s in the 4 s before a bellow against 93 to 111 at other times: 22 of 24 members entered a bellow
  at 95% or more. The old table let the healer meet the last bellow (935k of 1146k) at 80 to 85%, which is death. The cells before a bellow hold 9 and 3 member-seconds.
- **Not causes.** Absorbs, Astral Shift and Spirit Link: the logged amounts are after them. Maximum health: now the logged one (Ancestral Vigor 10%, Rallying Cry 17%). The
  potion is 522k, not 480k. The swings were not too wide: with 45% the logged health lies in the replays' 10 to 90% band 62% of the time, with the measured ones about 70% (80 is right).
- **What is left**: 101 of the 110 are the healer at the last bellow, where the log leaves it 18%. The healer had Nature's Swiftness and two Stormstream Totems for the 10 s before it;
  a table by missing health does not know that. Healing by projected missing health (1 to 4 s ahead) fits worse (171 to 882) and was rejected.
- **Held out** (`model_check.py`): the same table on the damage of seven other kills, without their healing cooldowns: none lost without swings; with them 296, 39, 218, 150, 0, 0, 0 (+25 to +17).
- With the kill's targets drawn again the reference loses 438: its cooldowns answered the targets it had, so this row is no check.

## 2. Toxic Spores 1234846

Spell data: 12 s, a tick every 2 s, stacks to 20; a tick deals the stacks times 148k, a new touch renews it, a dispel takes every stack. So **ticks a mushroom is the wrong measure**:
the reference's 51 ticks on 36 mushrooms are 92 stack-ticks, 2.6 a mushroom; the "1.25 against 3" of i1903fc is mostly that. The difference is who carries them.

| | reference (`spores_ref.py`) | ours, modelled (`spores.txt`) |
|---|---|---|
| tank | 60 | 46; 86 with the change |
| the four others | 32, nearly all on the healer | 135, on all four; 75 with the change |

- Reference: two bearers a wave, each cured once, late: Poison Cleansing Totem at 34 and 164 s, Remove Corruption at 48, 86, 94, 130, 173, 211 s, Detox at 91, 133, 220 s. The Brewmaster ticks at up to 8 stacks.
- Ours: six mushrooms go to three or four members. Detox and Remove Corruption (8 s each) are spent 0.5 s after the first two touches; the bearers after them tick for 6 to 12 s.
  In these pulls Poison Cleansing Totem had no dispel and no row; both came later (i1903dp, 1da71d3c55b). Its order (two bearers in reach) gives 30 and 150 s, as the reference.
- **Change**: the tank takes a mushroom within 12 yd while it stands at half health or more and carries at most seven stacks more than the next soaker (one more before).
- Tried without gain: the most stacks cured first (435), the tank cured last (422), cures that wait for the wave's last mushroom (484), against 441. The dispel orders stay.
- The tank stood within 12 yd of 54% of the mushrooms others touched (`tank_near.py`); the replay uses 58%. The tank's own health is not in the replay.

## 3. Healing on a member in danger

With a member missing 45% or more (`healer_casts.py`, casts a minute):

| | reference | ours |
|---|---|---|
| Chain Heal / Healing Wave | 19.2 / 7.0 | 16.7 / 5.2 |
| Riptide / Unleash Life / Stormstream Totem | 12.2 / 7.0 / 7.0 | 3.8 / under 0.7 / 0.9 |
| all | 78 | 39 |

- **Cause: the instant heals.** Direct heals are as large as the reference's (Chain Heal 85 against 91k, Riptide 136 against 147k, Healing Wave 313 against 285k). Ours fills the time with cast heals. The
  rows for an endangered member, written after these pulls, cast Riptide and Unleash Life only while walking and stood ahead of the Stormstream Totem row, so they would have kept it so.
- **Change** (`264_restoration.dsl`): for an endangered member first a granted Stormstream Totem, then Riptide, then Unleash Life, then Chain Heal or Healing Wave as before.
- **Estimate used in the replay**: 8, 6 and 6 more of them a minute at 190k, 300k and 277k, less the Chain Heals they displace, is about 60k/s: 153 to 200k/s at 45% missing, 213 to 270k/s at 60%.
- **Not causes** (`no_direct_heal.py`): of 231 drops under 55% health 71 got no direct heal within 5 s; 50 of these end with the pull, 6 were beyond 40 yd, 2 alone with a healer standing still. 20 of about 264 Chain Heals were cancelled.
  Before the second and later bellows 96% of our members stood at 95% or more (reference 92%).
- These pulls ran before Ancestral Vigor ahead of a bellow, the healing talents (i1903dp), Tidal Waves (i1903dl) and the rows for an endangered member. Our table is therefore low rather than high.

## 4. Six bellows, three raid cooldowns

- **Cause: the choice.** The planner saw only the next bellow and gave a heavy one two cooldowns: two at the second, one at the third, none at the fourth, Healing Tide Totem again at the fifth, none at the sixth.
- **Cause: the cooldown's length.** `RecoveryMsOf` read the spell row without talents. First Ascendant 462440 takes 60 s off Healing Tide Totem (reference recasts from 126 s, ours from 120.6 s), so the
  planner took a 120 s cooldown for a 180 s one and never planned it twice. The externals' helper had the same fault.
- Plans in the replay with the tank on the mushrooms (`plan-seeds.txt`): the rule before 700; Healing Tide Totem at 3 and 6 with the two others at 4 and 5 614; at 2 and 5 with 4 and 6 636. Spirit Link Totem at the first
  bellow as well as the sixth gives 576 to 591; left out, since the planner knows no repeat yet at the first bellow.
- Which of the three serves the last bellow moves the result by about 30 with opposite signs at 237 and 264 s (`plan_order.py`): no rule.
- **Changes**: `ModifiedCooldownMs` applies the caster's cooldown modifiers, for raid cooldowns and externals. `PlanSequence` plans the whole expected fight: the repeat of a boss event is read from its due times, the end from the
  boss's health loss, and the bellows expected before it join the plan. Every window gets its first cooldown before a heavy one gets its second; with fewer cooldowns than equally dangerous windows the last ones are
  served, each by the cooldown that is back soonest. A cooldown planned for a later bellow is held from the healer's own rows and the reactive window unless a member is at 25% or less. A pull with a pull plan keeps that plan.
- With the boss health of the five kills (`plan-live.txt`, a Python copy of the rule): bellows 3, 4, 5 and 6 at 237 s; 2, 4, 5 and 6 of 7 at 264 s, where the seventh ends 1 s after the end it reads; 2, 4 and 5 at 194 to 207 s.
- **The healer's own defensive**: Astral Shift at any pair of bellows gave 404 to 425 against 414 (run with the plan of bellows 4, 5 and 6): no change.

## What it cannot show

The tank, movement, reach and line of sight are not in it. The healer's casts are a table, not a rotation. The planner's rules are tested alone (`tests/game/BotCooldownSequence.cpp`, `BotSoakOrders.cpp`); the controller that feeds
them is built and booted, not run. The planner change reaches every boss whose raid damage event repeats, not only this one, and the cooldown lengths reach every external.

## For the later party run

`DB` = the run's event archive, `RUN` its id.

| number | command | before | expected |
|---|---|---|---|
| Toxic Spores by member | `../i1903fc/ours_soaks.py DB:RUN` | tank 1 of 96 | tank about half |
| the tank's health while it carries four stacks or more | `Combat.damage.taken` rows of 1234846 on the tank (`hp`, `max_hp`) | - | 40% or more; else lower `TankSoakStacks` |
| instant heals while a member misses 45% | `ours_healing.py DB:RUN ours.pkl`, then `healer_casts.py` | 3.8 / 0.7 / 0.9 | about 10 / 5 / 5 |
| healing on a member missing 45 / 60% | `heal_model.py ours.pkl` | 153 / 213k/s | 200 / 270k/s |
| bellows with a raid cooldown | `sqlite3 DB "select t,json_extract(payload,'$.what'),json_extract(payload,'$.spell'),json_extract(payload,'$.eta_ms') from event where feature='controller' and type='cooldown_plan' and run_id=RUN"` | 2, 2, 3, 5 | one each on four of six bellows, the last included; rows `expected` from the second bellow on |

## Checks

`checks.txt`. Scripts: `kills.json` and `heal.json` from `../i1903ev/refkills.py` and `../i1903fc/heal_events.py`; the scripts with fixed names read them, `ref.npz`, `ours.pkl` and `dj.sqlite` (the unpacked archive) from the working directory; `ref_npz.py` writes `ref.npz` from both, `ours_healing.py DB:RUNS ours.pkl` ours; `low_heals.py` lists both sides' heals.
