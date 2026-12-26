# The ridge pack with the Avatar of Determination, Den of Nalorakk at +21

28 fights in two rounds of 14 parties (8 of route `blood`, 6 of `log-22980036`) on commit f1d940014d2. **Result: fail**, 5 deaths in 4 fights, no wipe.

| check | wanted | result | |
|---|---|---|---|
| deaths | at most 1 in 28 fights | 5 in 4 fights; 36 fights of whole keys before: 11 in 8 | fail |
| the same, chance | | deaths a fight 0.18 and 0.31, p 0.23; fights with a death p 0.32 (one-sided): **no improvement shown** | |
| wipes | 0 | 0 | pass |
| Pulverize hits off the tank a fight | 0.75 to 1.33 of the logs' 0.28 | 0.39 (1.39 times; before 0.44) | fail |
| Glacial Tomb, mean first to last tick | the same of 2.09 s | 1.34 s (0.64): Freedom, Bladestorm, Cloak of Shadows and others end the root before the first tick | reason named |
| Rumbling Ward hits a fight | the same of 172 | 252 (1.46): the pack lives longer; per second of the pack 1.36 against 1.47 in the logs | reason named |
| pack no longer than in i1903ul | 143 s | 181 s, the Avatar itself 95 s in both; cause not proven | fail |

The fights before are bounded by Sentinel of Winter's pull, the staged ones by second 560: the two pack times are not measured alike.

## Two rounds are void

`void-round-a` and `void-round-b` (d38a9e153c7) showed 2 deaths in 28 fights and no Pulverize hit. **Pulverize struck nobody in them, the tank included**: the first
version of the script below read the radius of the wrong target (0 yd). They prove nothing about deaths or Pulverize. An earlier build stopped the server while its parties were placed (an assertion in the same script).
So there were three builds and four rounds, not one of each.

## The logs beside ours (18 logs, 36 fights of i1903ul, i1903uj, i1903uq)

- The core matches: Glacial Tomb every 20.0 and 20.3 s, Pulverize every 30.7 and 30.8 s, it lands 6.1 s after the first tick of a Tomb. A hit at +21 takes 184 and 179 k (Tomb),
  109 and 102 k (Ward), 181 and 200 k (Cryo Surge, 3 logged hits). Pulverize is not comparable at +21: no logged hit there.
- Pulverize finishes 2.8 (logs) and 3.1 times a fight. 7 of the 11 deaths before follow one: six of those members were held by a Tomb in it, one ran into it.
- Free damage dealers over 9 yd from the Avatar 2.5 s before it lands while a Tomb still stands: 23 % in the logs, 62 % ours (`stay.txt`).
- A Tomb holds 4.1 members a wave in the logs, 2.7 ours. Creatures struck during the Avatar's life: 8 ours.

## Changes

1. **A dealer stays while any breakable Tomb in the strike holds a member** (`PrisonToStayFor`), not only for its ordered one. It ran 46 times without an order in 28 fights.
   **It did not change what it is for: 62 % are still away at 2.5 s.** The way out the place order gives is 15 yd (median) where the straight one is 11, so the walk needs the time (`escapes.txt`). Open.
2. **A member at the edge of a strike waits there** (`ENTER_STRIKE_COST`). The Arms Warrior of pc stood outside with 1.2 s left and was sent 30 yd through the strike. One case in 36 fights; none in the wave.
3. **Pulverize strikes players whose centre lies in its 12 yd.** The area search adds 1.5 yd. In the logs 113 members are placed at the landing, none beyond 10.8 yd is hit and more than 20 stand at 12.8 to 13.5 yd (`edge.txt`).
   One earlier death (pg 970.8 s) was at 13.3 yd. Whether other spells of creatures have the same edge is not read.
4. **Stage: mid-run parties begin together.** Each key began before the next party was placed, 51 s apart; now within 0.3 to 7.3 s, after all are placed.

Members held by a Tomb inside Pulverize as it lands: 10 in 113 casts before, 5 in 88 now (`inside.txt`): not a shown difference.

## Deaths (`tables/deaths.txt`); no Forbearance on any of them

| party, second | member | killer | yd to tank, healer, Avatar | health over 6 s, % | ready |
|---|---|---|---|---|---|
| wc ca 365.6 | Subtlety | Avatar, held in a Tomb under Pulverize (719 k) | 16, 35, 10 | 100 100 100 100 90 19 | Cloak of Shadows, Evasion; Lay on Hands |
| wc ca 426.9 | Elemental | The Winter Squall, Harsh Winter, 5 ticks | 6, 10, 15 | 10 10 4 13 7 7 | nothing |
| wd db 365.4 | Subtlety | Terra Rumbler, Ward, after Tomb and Pulverize (550 k) | 21, 19, 6 | 81 81 71 73 61 62 | Cloak of Shadows; Blessing of Sacrifice, Lay on Hands |
| wd df 402.2 | Arms | Terra Rumbler, Ward, with Cryo Surge (7 hits) and Harsh Winter | 20, 18, 21 | 53 26 40 39 21 11 | Blessing of Sacrifice |
| wd yf 457.9 | Subtlety | The Winter Squall, after Tomb and Pulverize (482 k) | 18, 9, 9 | 45 50 82 85 4 5 | Feint; Lay on Hands |

## Open, by what it costs

1. All three Rogues died held by a Tomb through Pulverize, two with Cloak of Shadows ready, which ends the root. `BotRootBreak::Answers` spends an immunity only while more than two Tombs are left. proposed: also for a member
   held in a strike that lands within `LIFE_MS`, as for Divine Shield. Not written, not played.
2. The way out of the strike is 4 yd longer than it has to be (change 1).
3. For i1903vi: Lay on Hands was ready at three of the five deaths, Blessing of Sacrifice at two; before the wave a healer's cooldown was ready in ub, ui, qd and pc. Wanted: a member held in a strike that kills it gets Blessing of Protection
   (Pulverize is physical) or Sacrifice, valued with the Ward and Tomb ticks that follow.

## Server

Round c: median 1 ms, p95 202, max 806; 42 stalls of 1.0 to 1.9 s over the parties, most at seconds 339 to 375, in the fights; its two slowest minutes hold 2532 and 5641 updates. No death within 6 s after a stall. Its times are not reliable.
Round d: median 1 ms, p95 33, max 145, no stall. i1903ul and i1903uq have none, those of i1903uj begin at second 1249, after this pack.

Unit tests 823225 assertions in 1825 cases passed; SQL check ok; tidy gate 0 new; no `ASSERT`, `FATAL`, `Missing name`.
