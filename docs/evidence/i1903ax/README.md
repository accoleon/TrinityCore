# i1903ax: route pull 10 at +24, threat in the chained gather (item 1903)

Base: bots bcd6af4db17 (the controller's pull-walk lane of i1903au). Staging: `../i1903ai/den-key24.stage` (+24, Fortified,
Tyrannical, Xal'atath's Guile), one fresh party per suffix, no GM command after the stage. Parties a, b (build d184d772d3c)
were cut by the deploy of the fix; parties c, d, e ran on build 8bae6aee65b, telemetry run_id 4, in parallel. The "before"
reading is i1903au run_id 5 party f (build afdc6294485). Raw windows: `RAW-WINDOWS.md`.

Readers: `an.py DB RUN_ID SUFFIX` (i1903au's reader plus the `secure` rows) -> `run4-{c,d,e}.txt`; `gather.py`, `window.py`,
`threat.py` -> `pull10-before-after.txt`; `ref.py` (the reference, from `wcl-ref events`) -> `ref-pull10.txt`.

## Guide

Root `dungeon_guides/den-of-nalorakk.guide` at 299f5a46 compiled into the slice: the guide steps and chains into
`2026_12_20_03_characters_bot_dungeon_guide_den_route11_spirit.sql` (chain 21 without Spirit of Hunger 11000565), the route
into the generated encounter file `2026_12_18_02_characters_bot_encounter_guides_generated.sql`, edited in place (route pull
11 holds 11000625, 11000620, 11000622; The Heart of Rage route pulls 23-28 as on root). Both RELEASED in `updates`; the
slice's `bot_dungeon_route_pull` pull 11 holds the 8 spawns.

## Reference against the bots, route pull 10 (+24)

| reading | reference (114-160 s) | before (f, 34.6 s gather) | after (c, 39.0 s gather) |
|---|---|---|---|
| melee on members other than the tank | 0 | 2.66M, 49% of all melee (healer 2.8M from Thornclaw Gatherers, Feral 1.3M, Arms 1.3M) | 0 during the gather |
| members' damage taken, the rest | Rotten Supplies / Rotten Ground 10-15k/s each | 55-125k/s each | Feast of Misery 1238725 ~1M on each melee (the Spirit pack, now in the pull), Rotten Ground 0.9M on the Outlaw, Earth Bolt 0.6-0.7M on healer and Outlaw |
| tank casts in the gather | Keg Smash 5, Breath of Fire 3, Blackout Kick 3, Tiger Palm 2, Purifying Brew 2, Provoke 2, Celestial Infusion 1 | Purifying 3, Keg Smash 2, Breath of Fire 1 (Keg Smash, Tiger Palm, Blackout Kick refused `out_of_range` on the next leg's creature 36-93 yd away) | Keg Smash 5, Purifying 4, Breath of Fire 3, Blackout Kick 2, Tiger Palm 1, Celestial Infusion 1 |
| tank damage taken | 958k/s (amount + absorbed) | 103k/s | 198k/s |
| tank lowest health in the gather | survives | 43% (plan ended `tank_health` at 34.6 s) | 41% (plan ended `tank_health` at 39.0 s) |
| healer heals | (party survives) | 89k/s | 28k/s; the tank self 25k/s |
| Earth Bolt 1241214 (whole run) | 64 begun, 48 interrupted, 5 completed | 12 interrupted, 8 landed | 22 interrupted, 13 landed |
| gather duration | ~18 s (10 at 114.8, 11 at 120.7, Spirit at 122.2, 12 at 132.9) | 34.6 s, 14 units | 39.0 s, 17 units (17 planned, the route's Spirit pack in) |
| deaths | 0 | 5 (wipe) | 5 (wipe; tank killed by the Spirit of Hunger at 591.5) |

Per landed melee hit on the tank (reference: the whole run's landed swings): Thornclaw Gatherer unmitigated 1032k, after
armor ~815k; ours `original` 732-910k, so the creature's swing is in band. Landed fraction: reference 0.40 (Gatherer),
0.39 (Matriarch); ours 0.26 and 0.20.

## Cause

`BotPullApproachOrders::Execute` set the tank's victim to each gather leg's creature as the leg began (`tank->Attack(target)`),
while that creature stood 36-108 yd away. Its rotation aimed every cast at that victim, so Keg Smash, Tiger Palm and Blackout
Kick were refused `out_of_range` for the whole walk, and the creatures already drawn walked behind the tank with only its first
hits as threat (the Brewmaster's 950% threat aura 1258153 is present: `bots aura Viadoka 1258153` -> `4=950`). The members'
gather assist (`BotAI::UpdateChainGatherAssist`) attacked whatever reached them, with no threat rule, and their area damage
(and the healer's damage filler and heals) took the drawn creatures off the tank: in party f the Thornclaw Gatherer 00A9 took
3 tank hits in 5 s, then the Feral, Outlaw and Arms area hits at 598.3-599.2 s, and was hitting the Feral and Arms from 601.8 s.

## Changes

- `BotPullApproachOrders.cpp` `SecureDrawn` / `LeastHeld`: during a chained gather, before each leg's walk, the puller works the
  drawn creatures within 10 yd that it does not hold - one attacking another member, or the puller's threat under twice any
  other member's (the damage dealers' area ceiling is half the tank's) - standing still and attacking the one it holds least,
  4 s a leg and 12 s a gather at most. Rows `Group.pull.secure` (begin / held / bound, unheld count, lead, victim).
  `BotDungeonMgr.h`: the four `WalkSecure*` fields, cleared with the plan.
- `BotAIAssist.cpp` `UpdateChainGatherAssist`: a member does not attack a gathered creature the tank has no threat on (unless the
  creature attacks that member), and is held by `AssistHoldsForThreat` (the single and area threat ceilings) like the normal
  assist.

## Check (+24 to The Hoardmonger)

| party | route pulls engaged = planned | deaths before route pull 10 | route pull 10 | time to The Hoardmonger |
|---|---|---|---|---|
| c | pulls 1-8 exact; Spirit of Hunger pull with its Effigies | Feral and Outlaw (Keen-Eyed Striker) | 17 planned = 17 engaged (route pull 10 + 11 + Spirit pack + 12); no melee on non-tanks; tank 41% at 39.0 s -> plan ended `tank_health`; wipe 591-595 s | not reached |
| d | pulls 1-2 | wipe at route pull 2 (Spirit of Hunger 11000504, 154 s) | not reached: after the wipe pulls 3-7 are committed and engage 0 units | not reached |
| e | pulls 1-2 | wipe at route pull 3 (Spirit of Hunger pack, 163 s) | not reached: after the wipe the boon walk waits on Spirit 11000504 (`boon wait route_first`) | not reached |

The reference reaches The Hoardmonger at 270 s; no +24 party reached it. Route pull 1 (two Thornclaw Gatherers) takes 68 s
(party c: damage dealers 198-268k/s each, tank 154k/s), against the reference's route pulls 1-8 killed in one 21-62 s sweep.

## Still open

- **Healing throughput.** During the gather the healer heals 28k/s (party c) while the tank takes 198k/s; it casts ~11 spells in
  39 s, writes `heal/nothing` (`nobody in the party is below its band`) at 575.4 and 581.1 s, and two Healing Surge casts on
  the Outlaw are refused `SPELL_FAILED_OUT_OF_RANGE`. The tank walks 55-108 yd legs away from the members' wait point. The reference's
  tank survives 958k/s with the healer and its own Celestial Infusion, Purifying Brew and Expel Harm.
- **Gather length.** 39 s for 17 units against the reference's ~18 s; the reference tank uses Keg Smash at range and Provoke to
  draw the next pack (114.0, 117.6, 119.9 s) instead of walking into each creature.
- **Party damage.** Route pull 1 takes 68 s; the per-spec damage gap (i1903q readings) makes every fight 3-5x longer than the
  reference, which is what lets the tank's intake outlast the healing.
- **Earth Bolt** interrupted 22 times with 13 hits landed (party c) against the reference's 92% (59 of 64 begun did not complete).
- **Wipe recovery at +24** (known, held slice i1903at): party d re-commits route pulls 3-7 and engages nothing; party e's boon
  walk waits on Spirit of Hunger 11000504 after its wipe.
