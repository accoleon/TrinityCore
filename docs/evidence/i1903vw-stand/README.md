# i1903vw: the stand and the Volley, played on the head

**Acceptance: fail.** 28 stairs and 28 ridge plays (four rounds) on **448e86928bf**, which holds every change of server code and SQL of this branch; later commits
hold a unit test's includes and evidence. Two checks at the ridge fail: three stands under `melee_gate` of 9.5 to 9.8 s, and Sentinel of Winter woken early once.
A play is read from the key's start to the pull of its boss.

| check | wanted | result | |
|---|---|---|---|
| stairs: members struck by Poison Spear Volley | 0 | 0 in 226 casts; none on a raised spot | pass |
| stairs: deaths, wipes | at most 1, 0 | 1, 0 (i1903uw 2 in 14: plays with a death p 0.254, deaths p 0.259: no improvement shown) | pass |
| ridge: `melee_gate` stand over 5 s at Sentinel of Winter | 0 | 3 (bj 9.8 s, fj 9.7 s, sh 9.5 s, all the Rogue), 29 s; i1903uz 1070 s in whole keys. No other cause over 5 s | **fail** |
| ridge: the boss not woken early | 0 | 1 (dj), a second one not explained (dh) | **fail** |
| ridge: deaths, wipes | at most 2, 0 | 0, 0 | pass |
| the pack's length | beside i1903vb c, d | median 90.1 s; c 90.6, d 87.4, i1903vm 91.6 (`tables/packlen.txt`) | |

Pack by equal bounds: the two Frigid Maulers beside the boss's ground, first blow to the later one's end. 13 creatures are in it here, 14 in i1903vb, whose members come from the Avatar of Determination's fight.

## Server
- Boot clean, revision checked. Unit tests 823685 assertions in 1864 cases; SQL check ok; tidy gate 0 new.
- World update diff from the first second: median 2 ms, p95 77, max 1207 (298 readings, staging included; 18 without an answer). Host load median 47, most 76.
- Stalls in the measured plays, wall clock PST: 11:02:46 (2.2 s, 13 parties, seconds 4 to 11), 11:05:03 (1.7 s, 14 parties, seconds 136 to 148), 11:10:54 to 11:11:06 (2.7, 1.4, 1.3, 1.6, 1.0 s,
  round 3, seconds 21 to 47). No death within 6 s after one. In the first two other parties wrote rows all the time: only the round's own parties paused (`tables/updates.txt`).
- **World updates of each minute were not measured**: `Bot.Perf.Enable` is 0 in the slice, so `bots perf` answers nothing.
- **Logouts failed after rounds 1 and 2**, so those parties played on beside the next rounds until 11:11 and 11:12, those of round 3 to the end of the wave. That raises the load, and their later rows are outside the check.
- A first start of round 1 was refused by the stage reader (names with three equal letters); nothing was played. An unfinished build was stopped before the two whole ones.

## The death (stairs, blood)
fc 140.6 s, Holy Paladin, killer Stormbound Mystic 245139, Arc Lightning 1297778 (1021799 unmitigated). Health over 6 s: 871814 871814 921410 631417 600470 805945 of 964280. 5 yd to the tank, it is the healer.
Lightning Bolt 480316, three Searing Magma 365357, and 207243 through its own Blessing of Sacrifice, pressed 1 s before, at the same moment as the Arc Lightning. Forbearance none; Divine Shield ready,
Divine Protection 30 s away. No stall. For i1903vi: Sacrifice was pressed for another while the same spell was about to strike the Paladin, and Divine Shield was not pressed.

## What was corrected
1. **Raised spot.** In six archives (i1903uz, uq, ul, ux, uw, vm) two members stood on one under a Volley with every way refused as `step_up`, both on the same slab by 4736 -4864 (`tables/raised-before.txt`):
   vm pc 92.4 s (struck, 0 damage) and uw wc 93.0 s (it got out, `walk_escape`). `BotAI::JumpOutOfStrike` now also serves the open floor: down a ledge of 1 to 5 yd, as far as the lowest one carries (6.55 yd),
   then on foot to the spot the jump was chosen for, only when jump, landing and walk end before the strike (`BotFloorRules::LedgeOut`). Proof: `readers/ledge_replay.cpp` on the collision and navmesh files with the
   spots the server's escape offers: one way out at pc's place (18 yd at 240 degrees, landing 1.9 yd lower on the open floor), eight at wc's (`tables/ledge-replay.txt`). Drops of 8 to 15 yd round the slab are refused.
   **No such case came up in the wave**: the jump has not been seen on a server.
2. **A fighting creature's summon is no sleeper**: now `BotWayRules::MayBeWoken`, with a unit case.
3. **Magma Totem: the Paladin of pf did not stay beside it by an order, and its place did not matter.** Searing Magma 1246825 strikes one player within 60 yd every 0.25 s; the hits came at 1 to 43 yd. It had moved 13 yd out
   of a Volley. It took 6 of the totem's 8 hits in 1.6 s: **our server drew the target at random each time, retail spares the last two players struck.** In 19 logs a totem's next hit falls on the same player in 3.6 % of
   1504 pairs, ours 17 to 23 %; the third hit after is the most frequent (34 %, one of three), as with the last two left out. The rest are missiles that overtake each other. Corrected by a spell script (`spell_den_of_nalorakk_searing_magma_*`):
   the same player again 0.1 % of 1574 pairs, distinct players in five hits as in the logs (`tables/totems-before.txt`, `totem*-wave.txt`). This is server code for this dungeon, not a bot rule. Divine Shield not pressed is i1903vi's part.

## Open, with cause
- **The three stands (proved, not corrected: both builds were used).** `EntersNotice` treats a walk that begins 0.01 yd outside the boss's notice as one from far off: it may not dip inside, where one that begins 0.01 yd inside may.
  The Rogues stood 0.06 to 0.88 yd outside. proposed: `fromMarginYd < 1.0f` instead of `< 0.0f` in `BotWayRules::EntersNotice`. Offline all points of the three stands pass, and i1903uz's vd and we (92 s), which the present
  rule still refuses (`readers/gateedge.py`, `tables/gateedge-*.txt`).
- **dj 246.9 s (proved, not corrected).** Acid Rain 378597, the damage of the Restoration Shaman's Healing Rain (13 yd), struck the sleeping Sentinel while the tank still waited for the pack; also i1903uz wd 956 s.
  The members it stands under wait 18.6 yd from the boss. proposed: a healing area that also deals damage is placed clear of sleepers.
- **dh 231.9 s, not explained.** The boss was in combat 0.5 s after the plan was ready (`floor_ready`), without a pull order and without a blow of ours before it.
- After the measured window two members were struck by the Volley (dl 504.9 s, killed; bj 588.6 s, killed). Each followed a pause of 1.2 to 1.4 s in the cast: the spear landed 0.4 to 0.6 s after its reckoned time and the member had
  begun to walk back, bj on an ordered kick 0.3 s before it. By 11:25 35 deaths lay after the windows of the 56 plays (`tables/deaths-after-window.txt`, which also lists fc's).

## Files
`readers/` (`python3 -I readers/run.py READER ARCHIVE`; `WINDOW=1` reads each play to its boss), `tables/`, `vwr1-4.stage`, `RAW-WINDOWS.md`. The stages are i1903vm's with new names.
