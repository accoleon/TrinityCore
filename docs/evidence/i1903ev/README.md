# i1903ev: why +24 parties die to The Hoardmonger 241812 (item 1903)

Offline run: no party was staged. Ours: i1903dj runs 8 and 9, 27 pulls, all wipes. Retail: eleven Mythic+ kills, +14 to +25, 45 channels of
Spoiled Supplies; the reference is mplus-ref 26582959 (Warcraft Logs Rq8vjW6TXLaMwYPA#1).

## First deaths (`deaths.py`, all deaths in `deaths.txt`)

25 pulls have a recorded death. The healer was alive at every first death.

| killing ability | first deaths | who | when | cause |
|---|---|---|---|---|
| Spoiled Supplies 1234734 | 13 | Arms 8, Feral 3, Outlaw 1, Restoration 1 | 12 at 32-34 s, 1 at 74 s | boss script threw harder than retail; no bot saw the throws coming |
| Ravenous Bellow 1234681 | 9 | Arms 4, Outlaw 2, Restoration 2, Feral 1 | 50-60 s, the second bellow | missing mitigation, already in the merged tree |
| Earthshatter Slam 1234021 | 2 | Arms (pull 43); Arms, Feral, Outlaw at once (pull 44) | 22 s | they stood inside the boss's body, where a cone hits from behind |
| Hearty Bellow 1235125 | 1 | Arms | 93 s | the third bellow; not replayed |

- Supplies: full health at the cast, then two or three hits of 46-60% of maximum health, some 1.1 s apart. Arms and Feral had pressed
  nothing for it; the healer had started nothing ahead of it.
- Slam: the boss leaps to its fixed spot (4246.5, -5240.9); the members stood at (4244 to 4245, -5241 to -5242). `Unit::IsWithinBoundaryRadius`
  makes a cone hit everyone within 2 yd whatever the bearing. The hazard test looked at the bearing only and logged no hazard for them.
- Not used by members who are not the tank: health potions (the stage gave none) and Crimson Vial (no row). No healthstones.

## Abilities against retail

| ability | ours | retail | verdict |
|---|---|---|---|
| Spoiled Supplies, targets | 2, 1, 2, 1, 2, 1 throws at each 1.1 s tick, repeats allowed: up to 5 hits on one member | three waves (1.1, 3.3, 5.5 s after the cast) of up to three different members; 139 waves, none with one member hit twice; 3 hits at most, two hits at least 1.96 s apart | **script wrong**, fixed |
| Spoiled Supplies, flight | lands at once | 0.24 s at 0-5 yd to 1.54 s at 30-35 yd: about 20 yd/s | **script wrong**, fixed |
| Spoiled Supplies, size | 574k after mitigation | 531k in the reference | right |
| Ravenous Bellow, size | 978k, ticks 167k | the same before mitigation (1241k, ticks 219k) | right; mitigation differs |
| Toxic Spores | 148k a tick before mitigation, on everyone | same tick, mostly tank and healer, dispelled in about 2.3 s | right; Poison Cleansing Totem is in the merged tree |
| Bonespiked | 305 of 333 ticks on the Brewmaster | same tick size | right; the tank stands in it |
| Putrid Burst | 40 hits, 34 on the Brewmaster | 0 hits | follows from the deaths: nobody is left to step on the mushrooms |
| Earthshatter Slam | 4 hits | 0 hits | bots wrong, fixed |
| Resourceful Measures 0.57, Hearty Bellow 0.26 of expected casts | piles at 90%, 70%, 40% boss health; the wipes come at about 75% | same rule; the second pile is the meat pile that turns the bellow into Hearty Bellow | right: the pulls are too short |

## Changes

1. `boss_the_hoardmonger.cpp`, `SpellMgr.cpp`: waves of three different players on ticks 1, 3 and 5; 1234734 flies at 20 yd/s. Nine throws a
   channel as before; mushrooms unchanged.
2. The bots see the throws ahead. The timeline held only the dummy 1234233 with no target, so neither the healer's projection nor any
   defensive row counted them. `GetUpcomingCasts` now declares each coming wave; `UpcomingCast::Targets` carries three targets, and a member
   expects three fifths of a hit (`BotHealProjectMath::RandomTargetShare`).
3. `BotHazard::FrontArcHits`: a member inside the caster's body (2 yd plus 0.5) is inside a front arc whatever its bearing. This holds for
   every cone in the game, not only here.
4. Arms: Spell Reflection as the first hit is about to land (0.8 s) instead of 3 s ahead, so its 5 s cover two waves. Outlaw: Feint 1.2 s
   ahead instead of 3 s; Crimson Vial 185311 at 60% health or less.
5. `den-key24.stage` here: i1903ei's stage plus three health potions 271884 for the four members who had none.

## Replay (`replay.txt`, `replay-bellow.txt`)

First Supplies channel, 24 pulls, throws drawn again 4000 times, healing as a pool at the recorded rate. The old throws give 59% of
channels with a death; 12 of 24 (50%) were recorded, so the model is slightly too harsh.

| rule | channels with a death |
|---|---|
| throws as recorded | 59% |
| retail waves | 37% |
| and Spell Reflection on waves 1 and 2, Barkskin on all | 16% |
| and a quarter more healing in the channel | 7% |

The last two rows assume the presses and the healing happen; they are not measured. Feint is counted as nothing.

Second bellow: the 24 recorded deaths fall to 0 when the hits are scaled to the health lost that i1903eb expects of the merged tree, also
without the member's own defensive. That rests on i1903eb's numbers, which are predictions too.

**First deaths that remain:** of the 13 at Spoiled Supplies about 2 to 4 in 24 pulls (members drawn in all three waves, mostly Arms); the
9 at the bellow none in the replay; the 2 at the slam none if the members walk out in the cast time; the 1 at the third bellow is open.

## What this cannot show

- Whether the members press and the healer heals ahead: nothing was fought.
- Expected damage of three waves can make several members read as projected to die at Supplies. `defensive_held` then releases the ready
  defensive that recovers soonest: for a Feral whose Barkskin is down that is Survival Instincts, 16 s before the second bellow. The replay
  survives that bellow without it, with less margin.
- Reference Feral goes to Bear Form and Frenzied Regeneration around bellows 3 to 6; there is no such row, because leaving and re-entering
  Cat Form could not be tried here.
- Everything after about 61 s: later bellows, the empowered abilities, whether the kill fits in 237 s.

## For i1903es (healer)

The healer had no warning of Spoiled Supplies before change 2; its rows that read `projected_loss_pct` and `projected_hp_pct` will now start
up to 6 s ahead of each throw (`Bot.Timeline.HorizonMs`). First deaths of the healer itself: pulls 29 (Supplies, 74 s), 31 and 35 (second bellow, 52 s).

## Checks for one combined party run

Stage `docs/evidence/i1903ev/den-key24.stage`, first pulls, one wave. DB is the run's bots-events database, RUN its run id.

| number | command | before | expected |
|---|---|---|---|
| most throws on one member in a channel | `throws_ours.py DB:RUN` | 5 | 3 |
| pulls with a death in the first channel (29-40 s) | `deaths.py DB:RUN --first` | 12 of 24 | 4 of 24 or fewer |
| deaths at the second bellow (47-62 s) | `replay_bellow.py DB:RUN`, column `recorded` | 24 | 5 or fewer |
| Earthshatter Slam hits | `ours_abilities.py DB:RUN` | 4 | 0 |
| Spell Reflection, Crimson Vial, health potion uses | `window_ours.py DB:RUN PULL Arms 28 40` (or Outlaw) | 0, 0, 0 | one or more a pull |
| Resourceful Measures and Hearty Bellow against expected | `mplus-compare accept --ref 26582959 --ours DB:RUN` | 0.57, 0.26 | about 1 once pulls last |

## Checks run

`boot.check.txt`; earlier sets' checks pass (`i1903dr/boot.check` line 6 names the new Spell Reflection text); 409 offline test cases pass, two new; DBErrors.log
equals the slice's first boot without GUIDs; 53 failed Validate() lines as before.
