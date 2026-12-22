# The Hoardmonger 241812, +24: the throws 1234734, the Feral's defensives, bellows 4 to 7

First pulls only, counts and not rates. Wave 1 ran 02ae79547aa (corrections 1 to 3), wave 2 fcaab39ce9f (all four). Neither side was randomised: the older pulls are other builds, party runs 6 to 8 came through the dungeon, the waves were put at the boss.

## Result (`tables/outcome.txt`, `raid-cooldowns.txt`, `bellows.txt`)

| | run 6 | run 7 | run 8 | i1903iq base | i1903iq change | wave 1 | wave 2 |
|---|---|---|---|---|---|---|---|
| kills | 1 of 4 | 5 of 6 | 4 of 6 | 6 of 8 | 8 of 8 | 10 of 12 | 10 of 12 |
| median kill, s (reference 237.5) | 274 | 249 | 274 | 264 | 261 | 261 | 258 |
| deaths | 19 | 7 | 16 | 16 | 5 | 14 | 11 |
| pulls without a death | 0 | 4 | 1 | 1 | 6 | 7 | 9 |
| pulls in which the Feral died | 4 | 2 | 5 | 5 | 2 | 5 | 2 |
| bellow 7: raid cooldown / reached | 0/4 | 1/2 | 3/5 | 3/7 | 2/6 | 9/9 | 8/9 |
| died within 9 s of bellow 7 | 7 | 0 | 5 | 5 | 2 | 1 | 2 |
| bellow 4: raid cooldown | 3/4 | 0/6 | 1/6 | 1/8 | 5/8 | 10/12 | 0/12 |
| bellow 5: raid cooldown | 4/4 | 6/6 | 6/6 | 7/8 | 6/8 | 1/12 | 12/12 |
| steps by the Tank (reference 64 %) | 50 % | 47 % | 51 % | 45 % | 49 % | 52 % | 52 % |

- The two waves do not beat i1903iq's change wave (8 of 8, 5 deaths) in kills or deaths a pull. What they show directly is where the cooldowns go.
- Deaths by cause: wave 1 bellow 5, throw 7, other 2 (Hearty Bellow's bleed 1235125); wave 2 bellow 4, throw 4, bleed or spores 2, slam ground 1. Nobody but the Tank was hit by the cone 1235129.
- The wipes: wave 1 zd (Feral dead at 182 s in bellow 5, no raid cooldown) and zf (Feral dead at 76 s to three throws of .59, .59, .63 with no defensive, Outlaw 275 s, end 290 s); wave 2 ya (Feral 178 s and Healer 179 s in bellow 5, with Spirit Link Totem cast) and yg (Feral 200 s, two throws and a spore tick).

## The throws (`tables/reference-throws.txt`, `reference-throw-list.txt`, `throws.txt`)

| | throws a cast | hits a Supplies | most hits on one member in 6 s | most taken by one member in one Supplies |
|---|---|---|---|---|
| five references, 28 Supplies | 9 | 7.71 to 8.25 | 3 in each | 1.34, 1.84, 1.89, 1.25, 1.58 of its health |
| ours, seven sets, 412 Supplies | 9 | 7.52 to 8.08 | 3 in each | 1.64 to 1.88 |

- Three waves 2.2 s apart, three different targets each. Two hits of one wave on one member: 0 in every reference. The missing hits fit an Arms Warrior's Spell Reflection, which every reference party has.
- 1234734 hits its target only (no radius): no neighbour is hit. The members' spacing does not change who is hit, so positions were not compared.
- Targets fit three of five drawn at random, repeats included; not by distance, not never twice in a row. The Tank is drawn too.
- One hit, taken and absorbed, median: +24 reference Brewmaster .36, Restoration .47, Outlaw .43, Feral .54, Arms .47; ours .37, .50, .45, .57, .50.
- The script stands as it is.

## Between two hits (`readers/between.py`)

Members but the Tank hit two or three times in one Supplies: references 60, none died, 5 under .1 after; ours (runs 7, 8, both i1903iq sides) 413, 13 died. Health at the first hit 1.00 on both sides; healing between the hits .099 of the maximum a second in the references, .138 in ours. The Feral: with Barkskin or Survival Instincts standing 43, none died; with none 68, 7 died.

## Causes, by count

1. The Feral's Barkskin went out within 8 s after a bellow in 37 of 125 uses (33 pulls): the bleed's projected loss freed it from the whole-fight plan, and the throws 22 s later found it recovering. The bleed's projected loss does not tell who dies (`tables/bleed-threshold.txt`).
2. Bellow 7 without a raid cooldown: the projected end at bellow 2 (201 to 220 s in those pulls) left it out of the plan, so Healing Tide Totem went first and nothing was back.
3. The defensive plan was laid from the last expected burst back, so it changed with the projected end.
4. Found in wave 1: the open bellow was chosen by the mean of the members' own defensives. Bellow 5 stayed open in 11 of 12 and two Ferals without one died in it.

Bellow 4 without a raid cooldown killed nobody in 25 older pulls and 12 of wave 2. The references spend one there in 3 of 5, at bellow 7 in 1 of 3; none reaches a bellow 8.

## Corrections

1. `BotDefensivePlan::KeepsPlanned`: periodic damage alone does not free a planned defensive above 25 % health.
2. `PlanFight` with `BurstWindow::Chance` (`BotCooldownPlan::TurnChance`): bursts past the projected end count by their chance, falling to 0 over 40 % of the time left.
3. `PlanSequence`: turns past the projected end (`PastEnd`) come last, and one window goes without a raid cooldown rather than two.
4. `BurstWindow::Served`: a member's long defensives go first to the raid damage window without a raid cooldown. The raid plan weighs its windows by a plan that does not know this; with it, a replay put bellow 6 without one in most pulls.

| | older, 33 pulls | wave 1, 14 | wave 2, 14 (second pulls included) |
|---|---|---|---|
| Barkskin uses by its own row 0 to 8 s after a bellow | 37 of 125 | 9 of 48 | 6 of 50 |
| Barkskin ordered for throws | 28 | 30 | 27 |

Replay of 46 recorded pulls through the real planners (`tables/replay.txt`, `readers/replay.sh`), before and after: bellow 2 30 to 46 of 46, bellow 4 19 to 11, bellow 5 40 to 35, bellow 7 13 to 32 of 32, bellow 8 1 to 0 of 6. The replay does not know correction 4.

## What remains

- Bellow 5 killed two members of ya with Spirit Link Totem cast: both took the whole bleed with no defensive. The Feral's Barkskin comes back 60 s after the burst before it.
- Correction 4 reached Astral Shift and Die by the Sword at bellow 4 (12 of 12), Survival Instincts in 2 of 12: it is spent at bellow 2 before the turns are known, or at a throw at half health.
- Bursts come every 40 s and Barkskin every 60: about half stay without one. The +24 reference Feral takes Bear Form with Frenzied Regeneration at Supplies 2.
- Bellow 8 has no raid cooldown in the three pulls that reached it.
- The Tank's share of the steps stays at 52 %; nothing here changes it.

Staging: `den-key24.stage` once a party, `atboss-*.stage` once every keystone ran, then `logout-*` and `delete-*`. `GatherLearn` 0, `GatherMaxCreatures` 10. Checks: `checks.txt`.
