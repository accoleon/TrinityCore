# The opening of the three bosses of Den of Nalorakk that a pack is carried to, route `blood` at +21

Slice i1903tf, wave on commit **c4cd190ef0a** (base efecb5d1db1). Fourteen parties, one build, one wave: five one gather before The Hoardmonger, five before Sentinel of
Winter, four before Nalorakk (`set.stage`, `readers/make_stage.py`: i1903sy's parties and cooldowns, Spirit of Hunger 11000593 dead). **Acceptance: not met.**
2972b2c818b, the correction for Nalorakk's window, was made after the wave: unit case only, not played.

## Check (`tables/check.txt`, `readers/accept.py`)

| | The Hoardmonger | Sentinel of Winter | Nalorakk | asked |
|---|---|---|---|---|
| party damage in the first 10 s against log 22980036, each | 0.47 0.64 0.50 0.51 0.57 | 0.13 0.19 0.18 0.20 0.10 | 0.27 0.27 0.17 0.20 | 0.7 |
| the same in i1903sy | 0.51 0.38 0.25 | 0.21 0.15 0.36 | 0.23 0.12 0.31 | |
| window opened with the pack at the tank | 5 of 5 | 0 of 5 | 0 of 4 | 12 of 14 |
| median fight, s (log 206, 185, 181) | 210 | 205 | 209 | 200, 190, 190 |
| deaths before and in the measured fight | 0 | 0 | 0 | 0 |
| health lost against the damage rows | equal | equal | equal | 5 % |

Five fights a boss are few: 210 s at The Hoardmonger is no shorter than i1903sy's 204 s (three fights), although the opening there is better.
Party e went on from its boss and wiped on the packs after him (`tables/deaths.txt`).

## Where the opening's loss was (`tables/loss-before.txt`, `tables/loss-after.txt`, `readers/loss.py`)

The three damage dealers' missing damage a fight, in M, each second given to the first cause that holds. The order of the causes decides the split; it is no proof.

| | missing | pack away | members out of reach | cooldown spent before | other |
|---|---|---|---|---|---|
| The Hoardmonger, eight whole keys of i1903sg | 23.5 | 8.3 | 14.2 | 0.6 | 0.4 |
| after | 15.1 | 11.3 | 2.2 | 0.1 | 1.5 |
| Sentinel of Winter, six keys of i1903sg | 18.5 | 12.2 | 6.3 | 0 | 0 |
| after (eight fights: three parties went on to him) | 21.8 | 16.1 | 5.4 | 0.3 | 0 |
| Nalorakk, five keys of i1903sg | 15.2 | 8.1 | 7.0 | 0 | 0.2 |
| after | 19.7 | 10.7 | 9.0 | 0 | 0 |

"Pack away" here is less than 0.65 of the creatures within 10 yd of the **boss**; the burst plan counts those within 8 yd of the **tank**, who stands 7 yd from The Hoardmonger.

## What the logs do (`tables/opening-before.txt`, `tables/seconds-before/`)

Eighteen stored logs at +20 and above. At The Hoardmonger 0.8 of the pack is at the boss by second 5 of his fight in 17 of 18 logs (9 s in one), at the Sentinel within 7 s in 14
of the 15 that carry one, against 7 to 19 s and 15 to 20 s in ours. At Nalorakk only 22980036 has this opening (28 M); the others have 3 to 15 M in the first 10 s, so 0.7 of that log is more
than almost any other log does there.

## Causes found in our keys

1. The tank left its stand for the boss with the pack 36 to 97 yd behind (`goes_on`, `far_yd`; `BotPullApproachOrders::Collapse`).
2. With the pack gathered, target orders sent the members back to creatures that lagged: in the two keys of i1903sg read second by second, 0 to 9 yd from the tank nine seconds before
   the blow (one member 32), 48 to 81 yd one second before it (`readers/way.py`).
3. The boss's window opened at his first blow whatever stood at the tank.
4. While the pack was carried the burst plan still put the boss after that pack's death (`next_in_s` 73.7 with the boss 13 s away), so cooldowns kept for him were free.

## What the changes did

- Acts: at The Hoardmonger the window opens with 4 or 5 of 6 creatures at the tank in 5 of 5, and the members' share of the loss falls from 14.2 to 2.2 M.
- Does not act at Nalorakk: his window begins 2 s after the first blow in the plan, and the rule asked for exactly 0. Corrected in 2972b2c818b, not played.
- The Hoardmonger is not credited with a shorter fight.

## Open, by what was read

- **Sentinel of Winter: the tank drags him off as the fight opens.** A `tank_at` order for Raging Squall 1235623 (spot 4606, -5189) stands from the first second; the tank is 25 to 37 yd from
  its first place by second 7, and the pack follows until second 16. In 22980036 the tank keeps its place for 13 s. In party f Raging Squall is first cast at second 13. An order that waits for the opening
  is the next correction; not made, not tested.
- Nalorakk: the pack stands at the tank 20 s before the pull, then 38 to 50 yd from it at second 3 to 7. His door holds the pull (`boss_door`) until every creature is inside.
- The Hoardmonger: the Rogue's Shadow Blades and Secret Technique go out at second 5 to 7 (log 2 to 3) and she deals 3 to 8 M against 18. Not examined.
- Goremaw's Bite inside Shadow Blades and Shadowstep back to a boss are taken over from b670f09581a on that run's reading; their effect was not measured here. `GoesInFight` is left out.

## The 64 M Sentinel of Winter lost without a damage row

i1903sy's party d. From second 39 he loses exactly 1137 k more than the rows every 1.5 s until he dies (`tables/drain-by-second.txt`). At 36.0 s the Warrior casts Spell Reflection, at 36.95 s Blizzard's Wrath
1236289 (the arena's blizzard, ticks every 1.5 s) is reflected off him: the only reflected cast of that spell in that archive. The script ends that aura on players only, so it stayed on the boss, and as his own damage it has no
player's row. The script's cast is now not reflectable (`SpellMgr.cpp`). All 14 fights here add up; no reflection was staged. No other creature in i1903sy's archive lost more than 1.5 M beside its rows,
so its other boss times stand (`readers/acct.py`). Archives before it were not checked.
