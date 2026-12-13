# Traces from the 1778b b10/a10 evidence (offline)

Source: `stacks/evidence-archive-2026-12-13/docs/evidence/i1778b-cd/` (`b10a10-events-cut.sqlite`, `b10/Server-wave{1,3}.log`,
`a10/Server-wave{2,4}.log`). b10 = eb2a7eec36 (+ restore), a10 = 40fe178778 (sequence plan, window weight, guide timing).

## 1. The Twin Fangs (3421): tank low median 53.2 (b10) against 45.5 (a10)

Each pull's lowest tank (Combat.heal.tank_low) and the boss casts on it in the 5 s before (the boss script's cast lines):

| build | pull | tank | low | at | in the 5 s before |
|---|---|---|---|---|---|
| b10 | 36 ub | Vorgufen | 35.3 | 185.5 s | Envenomed 1310360 every 0.5 s, Eternal Venom 1290336 |
| b10 | 37 ua | Hornarbris | 51.7 | 177.5 s | (Vile Flood line, 2 tank hits 165-190 s) |
| b10 | 38 uc | Vorgufen | 53.4 | 185.5 s | Envenomed, Eternal Venom |
| b10 | 39 ud | Vorgufen | 53.0 | 89.0 s | Caustic Deluge 1289192 at 86.0, Envenomed |
| b10 | 40 ue | Hornarbris | 75.6 | 88.5 s | Caustic Deluge at 86.0, Envenomed |
| b10 | 56 we | Vorgufen | 54.8 | 177.6 s | (Vile Flood line) |
| b10 | 57 wb | Hornarbris | 59.2 | 185.1 s | Envenomed, Eternal Venom |
| b10 | 58 wd | Hornarbris | 62.3 | 185.5 s | Envenomed, Eternal Venom |
| b10 | 59 wc | Hornarbris | 0 | 417.5 s | wipe (779 s) |
| b10 | 60 wa | Hornarbris | 40.0 | 177.0 s | Vile Flood 1294605 at 172.5 with 8 Eternal Venom stacks |
| a10 | 46 ve | Vorgufen | 47.0 | 179.1 s | (Vile Flood line, 2 tank hits) |
| a10 | 47 vb | Hornarbris | 72.6 | 112.0 s | Stone Breaker 1289092 at 108.6 and 112.0 |
| a10 | 48 vc | Vorgufen | 47.9 | 183.5 s | Caustic Deluge at 179.5, Envenomed, Eternal Venom |
| a10 | 49 va | Vorgufen | 43.9 | 184.0 s | Caustic Deluge at 179.5, Envenomed |
| a10 | 50 vd | Vorgufen | 32.9 | 181.5 s | Caustic Deluge at 179.5, Envenomed, Eternal Venom |
| a10 | 66 xa | Vorgufen | 39.1 | 185.5 s | Envenomed, Eternal Venom |
| a10 | 67 xe | Hornarbris | 69.4 | 176.5 s | Vile Flood at 172.5 (2 stacks) |
| a10 | 68 xc | Vorgufen | 34.8 | 179.0 s | (Vile Flood line, 2 tank hits) |
| a10 | 69 xd | Hornarbris | 79.1 | 108.5 s | Stone Breaker at 105.0 and 108.5 |
| a10 | 70 xb | Hornarbris | 25.3 | 179.0 s | (Vile Flood line, 2 tank hits) |

15 of the 20 lows fall in 176-186 s: the Vile Flood window (guide raid_cooldown 1308556 9-21 s after Ithraz's Submerge,
the measured window 171-187 s), where Vexhul's melee (Envenomed every 0.5 s), Eternal Venom and Caustic Deluge (179.5 s)
land on the tank after the raid's Vile Flood hits (raid damage per second, both builds pooled: 7.8-16.4% at 172-178 s,
1-2.5% at 179-185 s). The boss script is the same in both builds.

Group (raid) cooldowns and externals in 160-190 s (Combat.heal.cooldown_used):

- b10: 20 group cooldowns in the span, all own casts, 2-3 per pull: Tranquility at 173.7-182.3 s (twice in 4 pulls),
  Aura Mastery at 174.1-180.9 s, Power Word: Barrier at 175.0-187.1 s. Their effects run to 182-197 s.
- a10: 9 group cooldowns, one per pull: the planned Tranquility of the Vile Flood row, fired at 169.6-170.6 s (pull 50:
  Baehelkvd's own Tranquility at 163.6 s, the defect 936d48c33a fixes). Tranquility (DurationIndex 32, 6 s) ends by
  about 176 s.
- Externals are the same lane in both builds and a10 puts more of them on the tanks (Ironbark 5 / 2, Life Cocoon 10 / 3,
  Pain Suppression 1 / 2, Blessing of Sacrifice 1 / 0, a10 / b10); they land at 173-178 s in both.
- Healing done to the tanks (Combat.heal.to_tank, kills, other healers): b10 Vorgufen 32.2 M + Hornarbris 25.4 M, a10
  22.2 M + 41.2 M; Vexhul's Envenomed swings on Vorgufen 166 (b10, 4 logs) against 214 (a10). Total tank healing is
  about equal; the split between the two tanks moved with which tank held Vexhul.

Cause, by path:

- `BotRotationMgrCooldownOrders.cpp:576`: a planned row is issued at `StartMs - BOT_COOLDOWN_PLAN_LEAD_MS` (2000) and the
  accepted order passes the gate at `:734`, so the planned cooldown is cast as soon as it is accepted: 1.7-1.9 s before
  the window opens (pull 46: issued 1940 ms before, fired 1755 ms before). A 6 s Tranquility covers 170-176 s of a
  171-187 s window.
- `BotRotationMgrCooldownOrders.cpp:742-748` (the planned-window guard) blocks every other own group cooldown of the party
  from the row's lead to the window's end, and `BotCooldownPlan::PlanSequence` (`BotCooldownPlanner.h:235`) gives a window
  one raid cooldown, never two. The b10 second and third cooldowns (Aura Mastery and Barrier at 175-187 s, the second
  Tranquility) are exactly what this removes; they covered the tank tail at 179-186 s.

So the lower tank low is the one-cooldown-per-window rule on a 16 s window whose damage comes in two parts (raid at
172-178 s, tank at 179-186 s), plus the 2 s early fire. Not pull variance: 7 of the 10 a10 lows are at 179-186 s, all
below 48, against b10's 35.3-62.3 there with the stacked own cooldowns. A fix needs a decision (a long window split into
two rows, or a second row for a window whose weight outlasts the first cooldown's effect, or the tank tail left to the
external lane) and conflicts with the acceptance's "windows with 2 or more = 0"; it is not fixed here. Firing the
accepted order at `WindowStartMs` instead of at its issue would move the Tranquility 2 s later (to about 178 s) and
still miss 179-186 s.

## 2. Nek'zali (3470): the Soulcoil Rite 1288772 death in a10

Pull 61 (instance 33, suffix xc, a10 wave 4): Muvlellxc (damage) died at 175.9 s to Soulcoil Rite 1288772.

Intermission timing (stage Stage One -> Intermission, Intermission -> Stage Two), all 20 pulls: b10 51.4-65.4 s / 124.2-141.9 s,
a10 45.4-56.0 s / 126.8-145.1 s; pull 61: 46.1 s / 136.7 s. Pull 61's intermission is not late.

What differs is the Soulcoil Rites. The boss script casts one Rite (raid damage + a stacking damage over time, and 5
energy) per source (`boss_the_venomous_abyss.cpp:892-906`, `Rite()`):

| pulls | Rites from Soulcoil Ignition | from Invoke | from Restless Amani at the well | energy at Stage Two |
|---|---|---|---|---|
| 18 of 20 (b10 10, a10 8) | 5 | 1 | 0 | 25 |
| pull 61 (xc) | 5 | 1 | 8 (3 at 81-87 s, 5 at 132-135 s) | 65 |
| pull 64 (xd) | 5 | 1 | 4 | 45 |

In pull 61, 8 of the 16 Restless Amani (261509) of waves 1 and 2 walked to the well and were sacrificed; the other 8
were killed (Dunoubrelxc 2, Kriadrarxc, Horechaexxc, Nouvialeltxc, pets). Every member then carried 14 Rite stacks. The
windows after the second batch: Soulcoil Rite 129-152 s (raid damage 91%, low 17%) and 153-184 s (96.3%, low 0) with no
group raid cooldown: every one was on its cooldown (Power Word: Barrier at 5 s, Tranquility at 34 s and 81 s, Aura
Mastery at 116 s); externals (Life Cocoon, Ironbark x2) were cast. Healing did what it could; the plan had nothing to give.

Cause: add control on the bot side, not healing, a cooldown plan or the boss script. The walking Restless Amani are left
without a kill order for long stretches in the intermission; that is open item 1784 ("Tactic planner leaves a walking
Restless Amani (261509) on Nek'zali (3470) with no order for long stretches"). The reference kill
(`wcl-ref show 3470`: 156.1 s, phases at 0 / 64.0 / 121.2 s, deaths 0) has the intermission shorter (57 s against 76-91 s
here). Not fixed in this slice (the tactic planner is item 1784's).
