# From the death of route pull 12 to The Hoardmonger's pull

Den of Nalorakk (map 2825), party run 1 of `i1903ea` (sixteenth round, six parties at +20, six at +24), against the stored +20 to +25
references. Offline: no party ran on this branch. The rules here have only been compiled, booted and run through the offline tests.

## The stretch, measured again

Our parties need 289-747 s (+20 mean 398, +24 mean 495), not 320-460 s: `i1903gi`'s figure starts at the last death of route pulls 1-12, this one at the last death of pull 12's own creatures. The six references
need 35-89 s (`ref_stretch.txt`; the +24 run 51 s). `causes.txt` has each party's seconds by cause; means, +20 and +24:

| cause | +20 | +24 | the references |
|---|---|---|---|
| carried route pulls 13 and 14 fought away from the boss | 75 | 53 | never: in the five runs with a stored boss pull 6-8 creatures are alive at the boss's pull |
| walks to the urns, mostly back from the Berry Bush | 45 | 58 | 1-4 members fill the urns while the tank draws the packs |
| Berry Bush 478: walk | 38 | 37 | used at 21-23 s of the key, by one member |
| Berry Bush 478: the Keen-Eyed Striker | 25 | 42 | not fought in this stretch |
| Spirit of Hunger 11000593 (left out by the route) at Salmon 498, alone or with carried creatures | 43 | 64 | the +24 run does not use 498: Fish 458 and Apples 479 instead |
| deaths: the fight, the revival, the way back | 63 | 62 | none looked for |
| creatures left alive, patrols, other creatures | 28 | 80 | not measured |
| healer mana hold | 18 | 22 | nobody fights for 6-24 s in all |
| last urn to the boss awake, ready walk, countdown | 24 | 31 | last urn to the pull 9.6-16.8 s |
| stands without an order | 17 | 19 | |

The references' offerings, second by second, with the user's fight and the distance to the tank: `docs/evidence/i1903ep/ref-offerings.txt`.
Apples 453, beside pull 13, is taken by one damage dealer 32-40 yd from the tank while the tank draws that pack (+21, +22, +25; by Arms in +24, distance
not logged). The boss's pull of the +20 run is not stored: its end is the last urn plus 13.5 s, and its carried pack is not known.

## Causes in the code and what changed

| cause | code | change |
|---|---|---|
| The carried pack was gathered in 6 parties and never reached a boss that was awake (`carry-opening.txt`). In 5 of the 6 (ta, tb, tc, te, tf) the urn the puller had chosen before stayed reserved for it while it drew the pack | `BotGateOrders::ShareErrands` | the choice is dropped when the carry opens |
| The puller used Apples 453 before the gather and woke pull 13 away from the boss | `BotOfferingOrders::Pick` | `BotGateRules::PickRank`: free gathers, guarded gathers, urns, then spawns the carried pack stands at. A pack too heavy for its boss counts as any route pull |
| The puller went back and forth between urns and gathers; members were sent to urns before a fight | the same, `ShareErrands` | gathers first; urn errands wait while a fight for a gather is ahead (`FightAhead`) |
| A member free for a use during the carry could not click, because the use itself still refused its fight | `BotGateOrders::CarryOutUse` | one test, `FreeForUse`, for the order and the use |
| ud: errands to Apples 453 ran out of time five times, the spawn was given up and Berry Bush 480 cost three packs | `BotGateOrders::Plan` | such errands end the errands to the spawn, not its use by the puller |
| Errands withdrawn and given again each second | `ShareErrands` | withdrawn without the 5 yd margin they are given with |
| The puller leaves the boss 20 s after its arrival; the boss wakes 17-20 s after the last urn | `BotPullApproachOrders` | 22 s from the arrival and from the last use, 45 s at most |
| Regroup holds of 42-90 s in te, ua, ud: a member at 8-12 yd whose every walk is refused | `BotPrepOrders::GatherHolds` | `BotAI::FollowWalksFail`: that member gets the hold's teleport |

The Berry Bush at the start is the seventeenth round's change (guard held by a control spell). It has not run on a server either.
Not changed: healer mana hold, the boss's wake-up and countdown, the walk around creatures the route leaves out. Not added: 479's guards to the carried
pack, as the +24 reference does.

## Replay

`replay.py` is a model of the stretch, not a run of the code: straight walks at a fitted 5.3 yd/s plus fitted fight, hold and use times. Fitted on ta tb tc ua
ub uc. On the recorded stops of td te tf ud ue uf it is off by 31 s on average, 59 s at most. Seconds saved on those six judging parties:

| | carry reaches the boss, no deaths, no other creatures | pack fought in front of the boss, recorded deaths, other fights and stands stay |
|---|---|---|
| with the Berry Bush at the start (this branch and the seventeenth round) | 136 to 576, median 279 | -17 to 186, median 65 |
| Berry Bush still late (this branch alone) | 51 to 482, median 190 | -102 to 92, median -25 |

The left column also drops the recorded deaths and other fights, which these rules do not remove by themselves: it is a best case. Even there the
model leaves 153-187 s with the bush at the start; the rest against the references is mostly the Spirit of Hunger, the mana hold and the boss's start.

## What the saved seconds cost in readiness

- The carry working means up to six more living creatures at the boss's pull (53-75 s of fighting moved into the boss fight). The
  `TankHolds` limit (half the tank's health) still refuses a pack that is too heavy; it refused ue's at 0.514.
- Every saved second is one second less of cooldown recharge and mana before the boss. The healer mana hold stays.
- The +24 parties all died to this boss. Whether they survive it with the pack is not answered here.

## What the next party run should show

- `Group.gate.use` of 11000478 in the first minute or so.
- `Group.gate.pick`: 11000469, 11000492, 11000458 and 11000498 before any urn, 11000453 not before `Group.pull.carry` `gather`.
- After that row errands for all urns left, the last one included, and no `boss_pull_failed`; the boss pulled with the pack alive.
- No regroup hold over 20 s with `gave_up`; `Group.follow.unstick` why `regroup` instead.
- If the boss is pulled with the pack and the +24 parties die sooner than in run 1, the carry is the first thing to turn off.

## Files

`state.py` is `i1903gi`'s with an absolute path; `tl.py` is the shared reader. The scripts read the recording and `i1903gi`'s pickle `/tmp/gi/run1.pkl`
and expect themselves in `/tmp/i1903go/w`, `state.py` in `/tmp/i1903go/gi`. `ref12.py` and `ref479.py` list the +24 reference's creatures and the Outlaw's casts.
