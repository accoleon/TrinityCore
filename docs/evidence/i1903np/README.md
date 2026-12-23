# The creatures that heal the pack, casters out of reach, a pack's projected life (item 1903)

Code only: no party ran on this build. "Before" is the eight recorded keys (`RAW-WINDOWS.md`). Proof here: the build, the boot, the unit cases
of four test files (`tables/unit_cases.txt`) and offline replays. No in-game effect is shown yet; the seconds are estimates.

## 1. Target order

- `tables/order.txt`: a Tender's life over the median Gatherer's: eight logs median 0.82 (the reference 0.63), ours 0.78. Its single-target
  damage over an even share: logs 1.63 (the reference 2.28), ours 1.64. Area damage on both alike. So the logs do strike Tenders first, not only
  with area damage, and ours already do on average: the 0.6 is the reference's own, not the eight logs'.
- What differs, `tables/order_entries.txt`: beside a living Tender ours put 1.81 on 241816, the logs 0.52.
- Cause: `BotPriorityEnemy::Cost` gave every caster the same 0.08, whatever its cast does.
- Change: `HealCost`: the share of the pack's health its heals give a second, times the share that lands, over the party's damage a second, times
  what the pack costs a second. An enemy that summons kill-first creatures still goes first.
- `tables/picks.txt`, seconds with a Tender and no Spirit (758): Tender is the priority enemy 0.73 before, 0.93 after. `picks.py` is a Python
  model of the rule with the party's damage fixed, not the C++.

## 2. Casters out of reach

- `tables/far_casters.txt`: 41 stretches of 4 s and more with a Tender off the stack, 505 s with an escort at some time, 14 s without;
  140 s before the first escort. Key ab, 144 s: 23 s.
- Cause: the way was tested to the caster's body. In ab the unpulled Spirit 11000565 rests 20 yd from the Tenders, so no way was clear, also not
  for a member that interrupts from 30 yd and stops far short of it.
- Change: `KickWayClear` tests the part that is walked. `tables/way_test.txt`: seconds without a clear way 97 of 432 before, 5 after (59 to 0 at a
  radius of 23 yd, 120 to 11 at 29). Creatures at their places at rest, radius assumed; the cooldown of the interrupts is not asked.
- The recorded rows never said which filter refused, so the cause is inferred from places. `controller/no_escort` says it from now on.
- Open: a stretch in which every interrupt is away gets no escort (ab, 139-146 s).

## 3. Projected life

- `tables/rumbler.txt`, `tables/lives.txt`: Terra Rumbler puts Rumbling Ward 1296518 on itself every 18 s, 20 % of its maximum health. The logs
  deal 48-102 M to 24.5 M of health. The projection knew health only.
- Change: `Shield` in the projection, `ShieldsOf` from SmartAI, amounts a script sets in `bot_creature_shield` (learned when seen larger). The
  party's measured damage counts what shields took.
- Real over projected life of a Rumbler: 3.67 before, 3.06 after. Not solved: the rest is the 30 % single-target share the projection puts on the
  creature with the most health, which dealers do not do (`tables/shares.txt`: 0.14 over even at 5, 0.065 at 12).
- Tried and dropped: that share by number of enemies. Three forms all fitted the deaths worse (log-likelihood -85.6 to -86.1, before -84.5).
- With shields the expected deaths rose from 21.8 to 22.3 (18 seen, 224 fights) and one survived gather of 17 became 14. The two death constants were
  scaled to the old sum: 0.97 / 7.75, expected 21.7. Three values were tried; at 0.95 / 7.6 that gather is 16, so single sizes carry noise.
- `tables/replay.txt`, creatures a gather: +20 9.0 to 9.2, +24 5.7 to 5.7; the second set 9.2 and 6.3, unchanged. No choice that changed
  falls below a gather that was taken and survived; two survived +24 decisions are chosen smaller than before (4 to 1, 6 to 4), at the size that was taken.
- Open: +24 with 12 and more creatures: 4 of 6 fights with a death, 2.6 expected, unchanged. Their projected fight time is right (0.9-1.06), so it is
  not the damage rate; six fights are too few to fit on.

## What to read in the next keys (estimates)

| part | row | seconds a key |
|---|---|---|
| 1 | `Group.controller.priority_enemy` with `heals` true; finished Healing Breeze | 3-5 |
| 2 | `Group.controller.no_escort` (`why`); `order` role escort within 5 s of a stretch's start | 3-6 |
| 3 | `Group.pull.capacity` decide `proj_absorbed`; `shield_rows` at startup | 4-9 |
