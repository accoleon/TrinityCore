# Gather size without an edge: a chance of a death over the fight (item 1903, slice i1903hu, base 5a9100c65a2)

Data: 267 closed gathers of eight telemetry archives (i1903hc, hl, hn, hr waves 1-2, hr wave 3, hs, party runs 3 and 4), 90 at +20 and 176 at +24;
a member died in 53. `readers/extract.py` reads them from unpacked copies, `readers/lib.py` runs the server's own header over them.

## Answers

1. **What flipped 9 to 4 (`sizes.txt`).** One field of one row: `other_drop` of Thornclaw Gatherer 241813, 500181 to 507429 (+1.4 percent).
   As the fifth Gatherer arrives (15.5 s) the drop of five of them plus the Striker's loss passed the full pool of the member with the least
   maximum health, the Feral. No other field of any row, no healing from 100k to 2M and no draw from 13 to 33.5 s changes that answer.
2. **Projection against what happened (`outcomes.txt`).**

   | the met creatures | died, foreseen | died, projected alive | lived, projected dead | lived, projected alive |
   |---|---|---|---|---|
   | +20 as logged (chosen creatures) | 0 | 28 | 0 | 62 |
   | +24 as logged (chosen creatures) | 8 | 17 | 9 | 142 |
   | +20 before | 8 | 20 | 6 | 56 |
   | +20 now | 18 | 10 | 24 | 38 |
   | +24 before | 19 | 6 | 77 | 74 |
   | +24 now | 19 | 6 | 46 | 105 |

   The old end lay a median 33 s before the recorded death and named the member's role in 10 of 27. How near a drop comes to a pool has no
   relation to who dies; the mean loss of the members and the square of the tank's have.
3. **Drift (`drift.txt`, `steps.txt`, `reach.txt`).** No survivorship spiral: a creature's damage a second does not fall with the size of the
   fight, and the rows settle at 0.7 to 1.1 of the seed. What moved them is scatter: one fight took up to 80 percent of a row. At a tenth at
   most the mean error is the same (0.226 against 0.224 for the tank, 0.251 against 0.239 for the others) and 1 to 3 percent of the fights
   move a row by more than 10 percent (15 to 16 before). The tank's reach seed 0.28 was low: 74 first segments have a median of 0.37.
4. **Smoothness.** There was none: one sample of one member at full health decided. Now 9 is taken with all four sets of rows and with every rate
   times 0.8 to 1.2; at 1.3 it is 6, at 0.7 14.

**The projected damage (`damage.txt`, `stand-kills.txt`)** is not too high. The logged 0.51 divides the mean over the whole fight by the peak at
the stand. Over the same 20 s from the stand the recorded damage is 1.09 of the projected (0.77 to 1.23), party run 4 first gathers 1.06. The fight is
projected too long, not too short: 0.78 of it is needed, mostly since the draw is projected at 33 s and takes 16 to 19. From the stand the kills
of the two waves take 0.7 to 1.3 of the projected time (median 0.97). The long draw moves the chance of 9 creatures from 17 to 19 percent. So no error of the
damage hid the early deaths: those were an error of the drop line alone. `proj_damage_mean` in the outcome row is the number to compare `damage` with.

## The change

- `BotGatherProjection.h`: every member adds a chance of dying each second, 0.046 times the share of its health it loses (mean of the members beside
  the tank) and 0.05 times the square of the tank's share. The party takes a gather while the chance of a first death over the projected fight is under
  0.25 (`MAX_DEATH_CHANCE`, times the party's scale after wipes). A pool projected a whole maximum below empty is a certain death (1 of 213
  survived gathers gets there). The drop line, the spike stacking and the 1.5 kill margin are gone, and with them the learning of drops.
- `LearnRate`: a fight moves a row by a tenth of the difference at most.
- `Bot.Dungeon.GatherLearn` (default 1): 0 reads the rows and writes none. **A wave that compares builds runs with 0**, or both sides start
  from the same rows; the parties' own fit (damage, healing, reach) still learns within the run.
- Chain begun and ended five times in 0.8 s: the pull is brought to a fight with the tank at 80.9 percent, 19 ms later it is at 44.6, the chain
  begins, stops on `tank_health` (45) and the same pull is picked again. `BotPullerRules::OverlapWaits`: it is not picked under that health.

Limits: the constants of the two halves of the parties differ by a factor of two (others 0.059 / 0.031, tank 0.061 / 0.038). Held out, a gather with a
death ranks above one without in 0.76 (`fit.txt`, logged rows); the number of creatures alone gives the same 0.76. The chance is of a *first death*: a
quarter is a choice, not a measurement. At 0.2 the +24 record lets 71 gathers through with 2 deaths instead of 96 with 5, and the first
gather (19 to 20 percent) would lie on that edge.

## Two waves: six +24 parties each (`den-key24.stage`, `wave1.txt`, `wave2.txt`, `whole.txt`, `run.check`)

Wave 1 bound 11 from the seed rows, wave 2 bound 17 from the rows wave 1 left (`rows-after-wave1.txt`).

| | wave 1 | wave 2 |
|---|---|---|
| first gather, creatures | 10 in all six (bound) | 10 in all six (15 refused at 38 percent) |
| chance | 20 percent | 19 percent |
| gathers with a death | 0 of 6 | 1 of 6 (Outlaw at 14.4 s, on the way) |
| tank's lowest health, median / worst | 47 / 36 | 51 / 19 |
| others' lowest, median / worst | 39 / 21 | 35 / 0 |
| second gathers inside the window | 10+1, 9+2 beside | 9, 7+2, 7+1 |
| chain begun again within 1 s | 0 | 0 |

- **After the window both second gathers of wave 1 wiped the party**: ua, 10 and 1 beside at 25 percent, tank dead 45 s in; ub, 9 and 2 beside at 20
  percent, healer dead 49 s in. In wave 2 the three second gathers of the window killed their pack; a later 13 of va at 22 percent had lost four members when the
  log ends. Of the six later gathers followed to an end or a death three had one, 1.2 expected; four more were cut off by the end of the
  log. Too few to call the chance too low, and over the record it is not (`later.txt`: later +24 gathers of 8 creatures and more, 16.0 expected, 15 seen),
  but a death in a second gather, without Bloodlust and with cooldowns spent, became a wipe both times in wave 1.
- The Outlaw of vf was hit once by a Gatherer, a critical strike of 1082k on 955k, just after its tag: the tag plan's risk, not the size's.
- ud (wave 1), vc and vf (wave 2) made no second stand; they are read to the end of the log.
- `delete-1.stage` also names `Scdhbqwkrub`, a template bot of the slice's own database, matched by its last two letters.

## What the next party run must show

| observable | expected | take it back when |
|---|---|---|
| first +24 gather, `decide` | 9 or 10 in every party, also in the last | a size that differs by more than a pack between parties with the same members |
| gathers with a first death over the sum of `proj_death_chance` | 0.6 to 1.5 over 50 gathers and more | over 1.5: lower `MAX_DEATH_CHANCE` |
| the same for gathers after the first alone | as above | wipes in more than a quarter of them |
| `damage` over `proj_damage_mean` | 0.8 to 1.5 | |
| `pull.chain` `begin` twice within 1 s | none | any |

## Merge note

- No SQL. The columns `spike_from_s`, `spike_stack` and `other_drop` of `bot_gather_incoming` are neither read nor written any more; they stay until no held branch reads them.
- `candidates` has a fourth part (`/N%`), `members` of the decide row a fifth (`:N%`): a reader that splits them by position needs the change.
- `bots.conf`: `Bot.Dungeon.GatherLearn = 1`.
- A branch that calls `NoteLoss`, `NoteGain`, `DropLine`, `WindowDrop` or passes `Walk` a margin does not compile on this one.
