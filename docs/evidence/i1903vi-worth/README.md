# What a defensive is worth, over whole keys: Den of Nalorakk at +21

Wave: 14 whole keys at once on commit e2fddeec63a, 7 of route `log-22980036` (va to vg), 7 of `blood` (vh to vn). Result: **fail**.
The tip differs from the wave's commit: the hold on group cooldowns is taken out again, because the wave speaks against it. The tip has not been played.
Controls: i1903uq (`log-22980036`, 8 keys) and i1903ul (`blood`, 14 keys). They ran on older bases, so a difference is not this branch's alone.

| check | wanted | result | |
|---|---|---|---|
| deaths | at most 2 in 14 keys, no wipe | 22 in 6 keys; vc, vd and vf lost most of the party | fail |
| timed without a death | 12 | 8 (11 timed; vd 1974 s, vc and vf given up) | fail |
| no death with an own defensive free over 1.5 s under 40 % | none | 6, all Earth Elemental | fail |
| no death with a healer's cooldown ready in reach | none | at least 3: vb 860 s (Sacrifice and Lay on Hands, 21 yd), vf 937 s (Lay on Hands, 15 yd), vm 225 s (both, 39 yd); sight not read, most other deaths have no reading | fail |
| presses a minute against the logs | 0.75 to 1.33 | Blood 0.76, Rogue 1.27, Elemental 1.21; Holy 1.48, Arms 1.55 | fail |
| damage reduced a press against the logs | 0.85 | Blood 0.84, Holy 0.79, Rogue 0.74, Elemental 0.67, Arms 0.59 | fail |
| median time | 1692 s, 1723 s | keys that ended: 1691 s (5 of 7, survivors only) and 1747 s | fail on `blood` |
| server stalls | listed apart | 1 of 1020 ms, no death after it | |

Keys with a death against the control: `log-22980036` 5 of 7 against 3 of 8 (Fisher p 0.31), `blood` 1 of 7 against 4 of 14 (p 0.62). Neither is proof, but 21 of the 22 deaths are on
`log-22980036`, and falls below 25 % health went from 0.03 to 0.11 a key minute. That the wipes are chance is not shown. `tables/fisher.txt` counts killing blows, five of them held by the Death Knight's Purgatory.
From The Hoardmonger's pull on: 1369 s (i1903uq 1434) and 1475 s (i1903ul 1479).

## What i1903si left

- Its wave had an error that a later, unplayed commit corrected: the bar fell to its floor whenever the defensive is back before the next pull, however long the fight still lasts. 725 of its 809 weighed
  presses had a bar below the rule's share. So that wave says nothing about the rule.
- The bar rule stays: seventy percent of the best stretch the recovery usually holds. Played over the forecasts of i1903uq and i1903ul (`bar-simulation.txt`) 0.6 to 0.7 presses for heavier stretches than
  the floor (42 s recovery: 67 against 52 % landed); 0.8 and more is worse for long recoveries. A higher bar with a boss ahead is therefore dropped for a member's own defensives.
- Group cooldowns kept for a heavier stretch (`better_later`): dropped. In 13 of 27 killing blows of this wave one was being kept in the 8 s before. The party's sum falls as its members die, so the rule
  keeps the cooldown just when it is needed.

## What was found and changed

1. **The forecast counted strikes a member walks out of.** `OutlookOf` read every announced strike in full. Pulverize 1240280: 238 announced hits on members at a projected -18 %, lowest health 87 %. In the Avatars'
   stretch of the forecasts of 90 % and more, 139 % was expected and 48 % landed (25 such a key); in this wave 146 and 67 % (18 a key): fewer, still twice what lands
   (minutes 10 to 16, `over-forecast-before.txt`, `over-forecast-wave.txt`). A strike a member still has the time to leave is no loss now (`BotDefensiveValue::Leaves`); one held in place has it in full.
2. **A redirect that ends at a share of its caster's health was taken to hand over nothing** when that share is reached. It hands over what leads there: `CasterFalls` counts that with the caster's own damage.
3. Effect on presses, `check-rates.txt`: every specialization is nearer to the logged rate than in both controls except Blood, which falls to 0.76. Presses by the rule's share landed 69 % in 8 s, those with a lower bar 43 %.
4. `BotHazardMgr.h` and `BotBurstOrders.h` name the classes they use: without it the unit tests of the base do not compile.

Members lose 200 to 260 % of their health a fight minute, the logged ones 290 to 330 % (the Death Knight 550 to 590 against 816). A press cannot reduce 0.85 of a logged one at the same rate; the levels of the logs are not read into the tables.

## Deaths before this wave (i1903uq, i1903ul: nine)

`deaths-before.txt`. Four of i1903ul's six fell in the Avatars' fight (ua 897 and 959, ub 933, ui 919), all with Glacial Tomb and Pulverize in their last 6 s. ub 89: ten ticks of Razor Dive after the fight; the healer sat
down to drink at 90 % of the member's health. ul 1654 and uqe 1616: three blows of 1255577, about 100 % each.

## Deaths of this wave

Every death with second, member, killer, hits and health over 6 s, distances, forecasts and refusals: `deaths.txt`; own answers and the press that had taken each: `deaths-own.txt`. In vc and vd (130 to 343 s) two bleeds, 1238725 and
1238439, ran on the same members at 15 to 45 % a tick, with the healer 6 to 19 yd away: the party stood together and was outpaced. Why two bleeds stand at once there and not in the clean keys is not read.

## Open

- **Blessing of Protection or Sacrifice for a member held in a strike**: a member in Glacial Tomb cannot leave Pulverize. i1903vb reports Lay on Hands ready at three of five such deaths and Sacrifice at two. The place is
  `PlanExternals` (`caster_falls`, `RedirectWaits`) in `BotExternalPlanner.cpp`. Not in this build.
- **A healer's reserve ready beside a dying member** (the three above): vb's waited on the member's own defensive (`own_defensive`), vf's healer was busy (`caster_busy`), vm's on the blow (`no_blow_near`).
- **Razor Dive over its whole length**: i1903vf reports about 150 % of maximum health in 11 s. The rule weighs 8 s (`WEIGHED_MS`).
- **A Paladin that bleeds itself gives Blessing of Sacrifice away** (i1903vf, not checked here): change 2 covers it only where its own forecast shows the damage.
- **Lay on Hands ready at three deaths of i1903vf's key vn**: its table has the healer at 15, 95 and 76 yd. The first went from 100 % to dead in one step, the other two were out of reach.
- **Aura Mastery is still spent before Loa Speaker Nanea**: 43 to 118 s before her pull in all 14 keys (`group-cooldowns.txt`), also with the hold in.
- **Earth Elemental** stood ready at every Elemental death: no rule presses it for danger.
- Holy and Arms still press too often: Divine Protection 1.65, Aura Mastery 1.51, Rallying Cry 1.95 and Die by the Sword 1.42 times the logged rate.
- `kept_for_window` and `guard_plan` refusals: counted (`kept_for_window` 366 in the two controls), not changed.
