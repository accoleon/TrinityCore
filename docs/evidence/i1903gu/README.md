# i1903gu: does the tank keep a gather's creatures in one stack

Den of Nalorakk (map 2825). Ours: party run 1 of i1903ea (run 50; copies ta-tf +20, ua-uf +24), key start to the first Hoardmonger pull.
References: six stored runs, +20 to +25, first 260 s. "In the stack" is within 8 yd of the tank. "Before" and "after" are before and after a
party's first death.

## 1. Time in the stack (`pooled.txt`, per copy `table.txt`)

| creature | party | n | in the stack, pooled | in after s, median / p75 | s outside, median / p75 / max | positions cover |
|---|---|---|---|---|---|---|
| Spirit of Hunger 245855 | references | 10 | 92% | 1 / 1 | 3 / 6 / 12 | 100% |
| | +20 before / after | 13 / 12 | 85% / 84% | 1 / 2, 1.5 / 22 | 6 / 13 / 46, 9 / 28 / 36 | 93% / 68% |
| | +24 before / after | 5 / 21 | 89% / 97% | 0 / 0, 1 / 2 | 9 / 13 / 23, 1 / 2 / 12 | 93% / 93% |
| Earthwhisper Tender 241814 | references | 18 | 75% | 4 / 14 | 16 / 29 / 36 | 99% |
| | +20 before / after | 21 / 21 | 60% / 74% | 8 / 27, 3 / 9 | 14 / 27 / 88, 4 / 19 / 73 | 97% / 78% |
| | +24 before / after | 6 / 36 | 82% / 88% | 2.5 / 5, 2.5 / 8 | 7 / 29 / 39, 4 / 9 / 55 | 97% / 98% |
| Starvation Effigy 245567 | references | 22 | 82% | 1 / 3 | 1 / 2 / 7 | 100% |
| | +20 before / after | 27 / 61 | 65% / 42% | 0 / 2, 0 / never | 0 / 4 / 16, 0 / 8 / 88 | 100% |
| | +24 before / after | 8 / 85 | 63% / 52% | 0 / 3, 0 / 0 | 0.5 / 3 / 22, 0 / 0 / 164 | 100% |

The median Effigy of ours is in the stack 94 to 100% of its life; its pooled share is pulled down by a few that live long far away.

Rows that give a creature's position: `Group/pull/stand_pack` (every 0.5 s, only in the gather and the stand's first 60 s),
`Combat/timeline/enemy_cast_begin` (`caster_x`, `caster_y`), and a melee swing (`damage/taken`: the creature is beside the member it struck).
An Effigy has one place. Seconds with none of these are left out: the last column is what the rest covers, least for a +20 party after a death.
Groups before a first death at +24 are small (5 to 8 creatures).

## 2. What brings a Tender in (`arrive.txt`, `kickers.txt`, `ourkick.txt`, `gap.txt`, `gapref.txt`, `kicktime.txt`)

Excursions over 8 yd for 3 s or more. References: 39, of which 37 ended in the stack.

| ended by | n of 37 |
|---|---|
| interrupted, the Tender walked | 23 |
| interrupted, the tank came back | 8 |
| not interrupted, the Tender walked | 5 |
| not interrupted, the tank came | 1 |

Before an arrival the tank came a median 0.1 yd nearer and the Tender walked 10.9. Grips and stuns are seldom. Outside the stack 50 interrupts
met 46 casts begun and 4 finished. The interrupts on a Tender over 12 yd from the tank came from a dealer or the healer in 24 of 26 cases,
standing a median 4.6 yd from it.

Ours at +20 before a first death: 26 excursions, 32 interrupts, 100 casts begun, 62 finished; 0.70 interrupts in 10 s outside against 1.69.
Of 185 casts begun over 12 yd from the tank, 30 of 38 were interrupted with a member within 8 yd and 6 of 74 with the nearest beyond 30 yd.
After a first death the tank came back in 22 of 47.

The server's movement is right. After a finished Earth Bolt a Tender walks 0 yd and starts the next 3.6 s after the last (references n 73,
ours n 159). After an interrupt it walks a median 20.3 yd in the references (n 40) and 22.0 in ours (n 18). It stays at its casting
distance for good unless it is interrupted, there as here. A distant kick comes 1.25 s into the cast there and 1.19 s here: no change.

## 3. Our side, by code path

* A member's order on a distant Tender ends with `range`: `BotAI::IsAssistTargetInReach` (`BotAIParty.cpp`) keeps a target within
  `Bot.Assist.Leash` of the nearest member. `guardsecs.txt`: 201 of about 286 Tender-seconds over 12 yd before a first death had no order.
* While the tank gathers, `ChainGatherOwnsMovement` (`BotDungeonMgrPullChain.cpp:433`) walks the members to the wait point whatever their order.
* `StandFarGuardYards` (`BotAITargetOrders.cpp:74`) gives one distant guard, with a tagger only within 20 yd of the pack.
* Effigies (`effigy.txt`): first hit within 8 yd of the tank, 137 of 137 are held; at 8 to 15 yd 11 of 15 (+20) and 5 of 7 (+24), references
  12 of 15, with a walk of 8 to 10 yd in 2 to 3 s against 10.3 yd in 2 s. No reference Effigy is first hit beyond 15 yd; 19 of our 178 are.
  They were left behind the gather or made by a patrol's Spirit. The tank asks only within `STAND_ANCHOR_YD` 30 (`BotPullApproachOrders.cpp:1837`).
* Two Effigies at once (`effproj.txt`): the tank anchored at one. Six pairs stood 8 to 14 yd apart, 59 s with one of the two outside. 32 pairs were wider.

## 4. The change

* `BotCasterEscort.h`, target order role `escort`. A caster with an interruptible cast that stands over 12 yd from the tank gets a member whose
  interrupt is ready on arrival. The member interrupts it there and leaves when the caster is within 6 yd of the tank or its interrupt is
  spent; the next member then takes its turn. Two go at once beyond 60 yd. At least one dealer stays. Nobody goes below 50% health, over 70 yd, or past the
  aggro range of an unpulled creature; one below 30% comes back. It works during the gather too.
* An ordered interrupt passes the rule that only the tank opens. An escort's own strikes wait for the tank's threat, as before.
* The tank does not walk to a caster with an open escort until it has stood 8 s.
* The tank holds between two immobile creatures up to 14 yd apart (`stack_between`), through the same step checks (healer, hazard, unpulled creatures).

Not changed: the walk back to an Effigy 30 to 60 yd behind the gather. That stays with the dealers.

## 5. Projection (`project.txt`, `project-grid.txt`; stands split alternately in tuning and judging halves)

Both sides are the same model of the 82 Tenders that lived 8 s or more. Compare `now` with `turns 2`, not with `recorded`: the model is worse than the
record even with today's interrupts (78% against 83% on the judging half), and the gain is about as large as that error.

| judging half, 38 Tenders | recorded | now | turns 2 (built) |
|---|---|---|---|
| in the stack | 83% | 78% | 85% |
| s outside, mean / p90 | 9.8 / 27 | 12.7 / 40 | 9.0 / 27 |
| Earth Bolts finished outside, each | | 2.07 | 0.85 |
| enemies hit by an area cast | | 4.11 | 4.08 |
| dealer-seconds away, each | | 0 | 7.7 |

Tuning half: 73% to 81%, 3.44 to 1.29 finished, 4.24 to 4.15 enemies. The area damage does not gain: the dealers' time away costs as much as the
Tender adds. Escorts that stay (`stay 2`) cost more, 4.02. The projection does not cover finished Effigy casts; the rule for two Effigies
touches 6 of 38 pairs.

## 6. Staged checks (`staged-1.txt`, `staged-2.txt`; `den-key24.stage`, one +24 party each, stopped after its second large pack)

Each party played from the key start, since no stage file starts at that pack.

* Check 1, build 1d8740da935: Tender 173 began a cast 42 yd from the tank with its escort beside it (the Arms Warrior, not the escort, interrupted
  that one), was interrupted by the escort 26 yd from the tank 5 s later, and stood at 6 yd after 11 s. Tender 225, 27 yd away,
  came in after three finished casts: an escort sent for the interrupt it would have on arrival was called off half a second later (`missed
  no_outcome` at 203.3, 208.3, 208.8). `InterruptServes` now counts the walk for an escort already sent.
* Check 2, the build with that change: 17 Tender casts, 2 begun over 12 yd from the tank, both interrupted by the escort; then every cast at 2 to 5 yd.
  No Tender was over 15 yd away, so the corrected case itself (an escort kept on a long walk) was not seen; the unit test covers it.
* Two deaths in check 1 (102 s and 270 s after the first pull), none with an escort order open. None in check 2.
* `stack_between` did not come up in either.

Two single parties show that the rule runs. They do not measure a gain.

## What the next party run should show

* `controller/order` rows with role `escort`; few of them `missed no_outcome` within a second of `accepted` while the Tender is still over 12 yd from the tank.
* Tenders at +20 before a first death: in the stack from 60% toward 75%; interrupts outside from 0.7 toward 1.7 in 10 s; finished casts from 62 of 100 toward 1 in 10.
* No death with an escort order open or just ended; if there are, look at `GO_HEALTH_PCT` and `MAX_WALK_YD`.
* `stand` rows `stack_between`, followed by both Effigies within 8 yd.
* Area damage in the stand no lower.

## Files

`refs.py` and `dist.py` make the tables' inputs from the reference logs and `../i1903gk/extract.py`'s pickles; `*.py` beside each `*.txt` made it
(`staged-*.txt`: `escrows.py`). Checks: `checks.txt`, `offline-tests.txt`. Raw telemetry: `RAW-WINDOWS.md`.
