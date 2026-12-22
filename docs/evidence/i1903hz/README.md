# i1903hz: the tank waits for its party before a creature that imprisons members

Base: slice/i1903hr 5a9100c65a2 with slice/i1903ho 7a07a08e3b6 merged. Two waves of eight +20 parties after The Hoardmonger (`../i1903ho/den-key20.stage`,
one `--suffix` a party, then `after-hoardmonger-1.stage` / `-2.stage`), 900 s, `Bot.Dungeon.KeystoneForces`, `ForcesLeaveOut` and `GatherMaxCreatures` 0.
Wave 1 ran 530f4a2a9cd, wave 2 f2d0e8caf21. **The last code commit, 8241969446b (overlap pull), is built, booted and unit-tested, not played.**

## Result

| wave | at the Sentinel | without a wipe | their seconds | median | wipes | deaths | Pulverize hits | on the tank | tank dead within its tombs |
|---|---|---|---|---|---|---|---|---|---|
| i1903ho 1 | 5 of 8 | 4 | 688 709 722 793 866 | 722 | 4 | 28 | 26 | 13 | 5 of 16 fights |
| i1903ho 2 | 5 of 8 | 4 | 643 678 708 788 889 | 708 | 3 | 22 | 24 | 10 | 4 of 16 |
| **1** | 4 of 8 | 4 | 651 653 710 817 | 682 | 4 | 27 | 15 | 4 | 2 of 15 |
| **2** | **8 of 8** | 7 | 626 636 687 765 775 791 826 854 | 770 | 1 | 10 | 10 | 3 | 1 of 16 |

- The parties live, they are not faster: the medians of parties that arrive are not lower than i1903ho's, and the references need 515-550 s.
- Eight parties a wave prove no rate. The base also differs from i1903ho's (merge round C), so the whole difference is not this rule's alone.
  The closest reading of the rule itself is the last column and `wave*-avatar-fights.txt`.
- Wave 1's wipes: zc before the Avatar (Territorial Matriarchs); zb and zh with the tank's nearest dealers at 79 and 74 yd; zd below.
- Wave 2's wipe: yc, a pull that was no gather (section 3).

## 1 References (+19 to +25, 11 tags, 44 volleys: `ref-avatar-tags.txt`, `ref-tombs.txt`, `ref-wind.txt`)
- At the tag the second nearest member is 16 yd away (median, at most 40). The first tombs come 7.8 to 12.1 s later.
- At every one of the 44 volleys a damage dealer stands within 6 yd of the tank. Its tomb is broken after 4.8 s (median, at most 8.6) by the dealers beside it, mostly the Rogue.
- The Avatar is tagged in the middle or near the end of the gather: first packs up to 28 s before it, Frostfangs and Maulers 1 to 7 s after, The Winter Squall 2 to 6 s
  after with the members 2 to 16 yd behind. One reference (+24) waits out the wind with its drawn creatures and tags 4 s after it.

## 2 i1903ho's 32 fights (`i1903ho-ho*-tagtomb.txt`, `-windtag.txt`)
The Avatar already was the last or second last leg, so drawing it last changes nothing. Members were 26 to 165 yd behind at the tag. No dealer within
10 yd at the first tombs: tank hit in 9 of 12 fights; else 7 of 20. Why they were behind:
- Route pull 20: Harsh Winds begin 6 s before to 6 s after the tag. The members go to shelters 40 to 90 yd back and stay 10 s; the gather keeps the tank out of its own.
- Route pull 21: after the Avatar the tank walks on 40 yd to The Winter Squall (5 of 7 hit; without that leg 1 of 9), melee members stay at loose Maulers.

## 3 The rule (`BotPullJail.h`, `tests/game/BotPullJail.cpp`)
- **Known before the first tomb**: `BotPullApproachOrders::Jails` reads the creature's spells: one of them, or one of the same name within 10 ids, roots its
  target and summons a creature on it. No creature or spell id in the code. What `NoteJailer` learns still counts.
- **Before the jailer's leg** the tank waits 38 yd off until two damage dealers are within 25 yd, at most 8 s; and as long as Harsh Winds would meet it before the party stands
  together, in its own shelter. All waits of a gather: at most 35 s, not counted in the gather's bound.
- **A pack within 30 yd of the jailer** waits as its leg (wave 1: zb and zh drew the Frostfangs and got the Avatar with them).
- **Once the jailer fights**, a creature more than 28 yd off is drawn only with two dealers within 15 yd; after 4 s it is left to a later pull.
- **The overlap pull** (`BotPrepOrders`) follows the same test (row `leftover`, `refused`, why `jailer`). yc: the tank left the Avatar 0.9 s after its aggro for a pack
  56 yd away with dealers at 3, 31 and 35 yd. In the four waves 7 of 62 overlap pulls would have been refused then (`overlap-pulls.txt`); they are asked again. Not played.

Time (`wave*-held.txt`): 182 s in 17 gathers in wave 1, 235 s in 20 in wave 2, so about 29 s a party; with the Avatar a gather lasts 31 s (median, begin to stand)
against 19 and 16 s in i1903ho. Most of it is the wind, which i1903ho's parties met with the tank outside a shelter. Harsh Winds deaths: 0 in both waves.

zd's tank was not alone: two finished Frigid Roars (1309919, 50 % of movement speed and haste a stack, two stacks) took all its speed as Pulverize was cast
(`wave1-creep.txt`). The Maulers finish 4 to 5 % of these casts here, 5 and 10 % in i1903ho, 7 to 9 % in the references: no fault, a rare case (`wave*-frigid-roar.txt`).

## 4 The last leg to The Winter Squall that went `blocked_straight`: no fault
All four rows (ha, hh, ih, id) are the leg's first plan, in the tick of the taunt, blocked by the pack just drawn. 0.3 s later the same leg is planned as `detour`.

## 5 The shelter ring (85c9b6cda49), played for the first time (`wave*-shelter-spots.txt`)
No member stood unsheltered on a shelter's spot (328 and 295 wind rows). The four rows in wave 2 (yf) are escapes from a tomb or the Avatar, no shelter spots.
The `shelter.hold` rows with `spot_yd` below 1 and `sheltered` false (53 and 54) all have `spot_yd` -1: members at the area's entrance without a shelter.

## Merge note (slice/i1903hx changes `BotPullApproach` and `Advance`)
`Advance` has one new line, `if (gather && JailHolds(...)) return;`, after the arrival check and before the leg gets its order; two smaller ones subtract `Pull.Jail.HeldMs` from
the gather's bound and reset `Jail.Wait` when the legs end. `Execute` returns `JailStand` while the tank waits; its `LATER_DRAW_YD` test skips jailers' legs.
Everything else is in functions of its own. Keep both sides. `tests/game/BotPullApproach.cpp` holds the cases of i1903hr and i1903ho.

## What the next party run must show
1. The overlap pull beside the Avatar: `refused` `jailer` rows, no tank 28 yd or more from its dealers at the first tombs outside a gather.
2. Pulverize on the tank in at most 1 of 16 Avatar fights, no wipe there, with `KeystoneForces` at its live value.
3. The seconds the waits cost: the wind waits (17 to 24 s) are the largest part. A gather that begins right after a wind needs none.
4. Deaths now left: the healer in its tomb (Pulverize, yd 567 s), single members at The Winter Squall in route pull 21 (yb, yc, yd).

Readers: `readers/` (`SETS` names the archive, run id and suffixes, `NAMES` wave 1's names). Raw telemetry: `RAW-WINDOWS.md`.
