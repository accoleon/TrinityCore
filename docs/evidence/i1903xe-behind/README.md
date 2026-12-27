# Members a prison holds away from the party

Den of Nalorakk +21, the ridge pack to the death of the Avatar of Determination, 28 parties of `log-22980036` in two waves of 14 (`set-a.stage`, `set-b.stage`), `MapUpdate.Threads = 8` in
the slice's `worldserver.conf`. The waves stand on two builds: b also holds changes 6 and 7 below. The Avatar died in all 28 fights.

**One point of the check is not met to the letter: one held member of 382 was out of the healer's reach for more than 3 s; in the logs none of 187 is. The set shows no worsening, and it does
not prove that the change is what removed the rest: those cases are rare in the archives too (p 0.35).**

| | logs (18) | archives (i1903vr, wk, wt: 126) | i1903wt wave b (28) | this set (28) |
|---|---|---|---|---|
| fights with an order of the tank to pull or go on while a member is held apart or stands over 40 yd from the healer (`begun.py`) | - | 8 | 2 | 0 (p 0.35 against the archives) |
| held damage dealers over 40 yd from the healer for over 3 s (`held.py`) | 0 / 187 | 9 / 1713 | 0 / 380 | 1 / 382 (p 1.00 against the logs, 0.70 against the archives) |
| deaths / fights with one | 3 / 3 | 11 / 10 | 2 / 2 | 1 / 1 (p 1.00 against wave b, 0.69 against the archives) |
| deaths of a member left behind | - | at least 4 | 1 | 0 |
| pack, median / mean s (`packs.py`) | 97 / - | - | 139 / 140 | 143 / 140 (24 fights, p 0.94; four of wave a are cut at 560 s) |
| world tick, median / p95 / max of the samples, ms | - | - | 14 / 37 / 224 | a 1 / 10 / 19, b 1 / 31 / 87; longest single update 219 and 349 |
| server stalls | - | - | - | 0 |

Fisher two-sided for counts, permutation of the means for the pack. The logs' deaths and pack are the README of `i1903wt-apart`'s.

## What the logged parties do

187 holds in a Glacial Tomb. The member is held 4.0 s (median; 90 of 100 under 7.2), 5.6 yd from its healer, never more than 31. The tank's largest distance is 5 yd at the median, 41 at 99 of 100.
It strikes a new creature during 9 holds, always within 13 yd of the member. In 152 no cast frees it: the dealers break the prison. No logged member is held in the winds, so the logs hold no model for that.
The tanks do begin creatures with a walking member far from the healer (46 of 139 creatures over 40 yd, `newmob.py`): only a held member stops the next pull.

## Causes

1. `kb qc`, `kb qf`, `vr` (Elemental): it sat out the wind in another shelter 45 to 50 yd off and the next Tomb caught it on the way back. The near prisons ranked first, the far one's order was refused for range,
   the healer did not walk, and after the 9 s stand (`BotPullJail`) the tank went on.
2. `tm` (Arms): the tank, freed first, went on to its gather's stand while Arms was held; nothing asked for the members on that walk.
3. `vb`: the healer had crossed the ring once; the second time `BotAI::CanCross` refused, since it stood in Pulverize's area although the walk led out of it in time.
4. `kc qc` 350.3 was misread before: Blessing of Freedom was not ready. The fallback rows of `65_holy.dsl` cast it on the tank at 350.32, without a root order. Two such casts in 140 fights; left as it is.

## Changes

1. `BotHeldMember.h`, `BotPullApproachOrders::WaitsForMember`: the puller of a gather stands while a held member is over 30 yd from it or from where it goes next, or out of the healer's reach, then until that
   one is within 22 yd. At most 14 s a wait and 24 s a gather, not below 30 % health.
2. `BotPrepOrders::UpdateLeftover`: no next pull while a member is held, at most 10 s.
3. `BotAITargetOrders`, `BotAI::PartsFromParty`, `BotPullChainOrders::OwnsMovement`: every dealer strikes the prison of a member held apart, and walks to it while the puller stands for it.
4. `BotDispelPlan::PlanHealCrossing`: the healer walks to a held member out of its range or sight at any health and stays until it is free, unless a lower one at 50 % or less would be left.
5. `BotAI::CanCross`: a strike's area the walk leaves before it lands does not hold the healer.
6. `BotAI::UpdateDispelCrossing`: the walk to a held member begins once. In wave a it began again at each update (142 rows in `tl`) and its end did not give the feet up.
7. `BotAI::BeginFaceHoldStrafe`: a cast's strafe does not lead back into a hazard the bot has just left; the cause of `te`'s death. A change outside the task, its own commit.

## What the orders did

The puller stood for a member twice, both in wave a: `ti` 514.6 for 5.4 s, `tm` 298.2 for 5.9 s. The healer walked to a held member in `tb` and `tl` (wave a); no case arose in wave b, so
changes 1, 3, 4 and 6 are not seen at work on the final build. The next pull was kept in 111 rows (`tables/waits.txt`); their seconds are not counted one by one, the pack is not longer.
No row was looked for that shows change 5, and no fight that shows change 7.

## The hold out of reach

`tb` 265.4, Subtlety, held 12.5 s, 10.2 of them over 40 yd from the healer (52 yd from the tank, 54 from the healer). It sheltered from the wind in another shelter than the other four, and a Tomb caught it there.
Nobody walks out into the winds; the healer set out at the first calm second (274.2) and it was in reach at 275.6. Health 100 to 35 %. No cast freed it. Two shelters in one wind stay possible.

## The death

`te` 463.41 (15:21:43, no slow second), Elemental, killed by Pulverize 1240280 for 1086 k of its 1045 k health. Health over 6 s: 100 100 100 100 100 100 99. Not held (free since 455.8), tank 11 yd, healer 13 yd,
Avatar 12 yd. It had walked out of the area by 460.1; Chain Lightning and Lava Burst under Spiritwalker's Grace then strafed it round the target back in, four times. No heal or shield was missing: it was full.
Astral Shift was not pressed. No Forbearance.

## Not proved

- That fewer members are left behind: 0 of 28 fights against 8 of 126 is within chance.
- The last seconds of four packs of wave a (`ti`, `tj`, `tn`, `tk`), cut at 560 s after the Avatar's death.
- Reach is measured as distance; a member in range but out of sight counts as reached in `held.py`.

Checks: `tables/unit-tests.txt`, `tables/tidy.txt`, `tables/sql-check.txt`. Readers run from `readers/` with the archives unpacked as `<set>/<set>.sqlite` below `base.W`.
