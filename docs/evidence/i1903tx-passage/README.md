# The Shroud passage through the causeway pack, and what a party does when a passage fails

Den of Nalorakk, the `blood` party at +21, 14 parties (`set.stage`), from the first step to the end of Loa Speaker Nanea 244889.

**The wave ran on 20240a2ae67, the last code commit of the branch.** Two of its rules never came into use in the wave; see "Not played".

## Result: fail (causeway median)

| check | result | |
|---|---|---|
| all pass to the causeway | 14 of 14 | pass |
| the five creatures sleep on in >= 13 of 14 | 14 of 14 | pass |
| no party stands without a pull or a walk for more than 20 s | longest 11.5 s (txg, at the passage's start) | pass |
| causeway median <= 62 s | 66.4 s (49.0 to 76.1) | **fail** |
| second Warbringer dead <= 8 s after the first in >= 11 of 14 | 12 of 14, median 3.6 s; the others 9.2 (txj) and 13.8 s (txk) | pass |
| Nanea median <= 90 s | 83.6 s (74.6 to 100.2) | pass |
| no wipe, >= 13 of 14 without a death | no wipe, 14 of 14, no death to list | pass |

Before = i1903tn: causeway 66.2 s, Warbringers a median 13.5 s apart (none of 13 within 8 s), 2 passages woken, 1 party standing for good.

## Who woke the five: Seriously Sharp Seashell

All three woken passages (i1903td a, i1903tn b and h; `tables/woken-by-second.txt`) go the same way. No pet, totem, late member or call for assistance starts it:

1. 1.3 to 3.4 s after Shroud of Concealment the Elemental Shaman gains Seriously Sharp Seashell 1292299 from Gebbo's Bottomless Bag 1292291. It bleeds its
   bearer once a second.
2. The first tick takes the concealment 115834 off the shaman; it is laid on again a quarter of a second later, and off with the next tick.
3. The shaman is then 11.5 (b) and 14.8 yd (h) from the nearest sleeper. It is attacked within 0.1 s of a tick, and the pack comes with it.

The bag should not have given anything there. In i1903tn 89 of 364 artifacts fell on no damage or heal of the shaman; of the 67 that came with Ghost Wolf on, 65
fell on a whole second since Ghost Wolf began: the pulse of Spirit Wolf 260881, a cast on itself that is no action. In six stored logs all 510 dated gains
fall within 60 ms of a hit or a heal of the bearer, none in 277 quiet seconds as Ghost Wolf (`tables/bag-logs.txt`). `spell_proc` now limits 1292291 to
damage and healing. In the wave 0 of 308 gains were quiet.

This lowers the number of artifacts a Ghost Wolf shaman gets, so it costs a little damage; it follows the logs. Other item auras that may proc from procs were not checked.

## The logs' passage

`tables/passage-logs.txt`, `passage-logs-by-second.txt`; a log has a place only where a member casts, so the jump and the healer's way are mostly unseen.

- The rogue casts Shroud, one per passage. 11 of the 14 logs with a Shroud here lay it at 4705 to 4712, 70 yd before our start at 4780; 3 at 4780 to 4791, as we do.
- 22980036 (1084 s): Sap +2.9, Shadowstep +6.9, Distract +8.4, Sap +9.4; the rogue passes 8.5 yd from Loyal Saberfang 12197001. The tank strikes the next pack at +13.2.
- 26968381 (1338 s): Shroud at 4780, Sap +1.9, the tank strikes at 4849 after 5.6 s, the others follow up to 9 s after the cast. No one is waited for.
- Ours: the walk takes 8.6 to 9.3 s, every member passes the nearest sleeper at 4.6 to 5.0 yd. i1903sg: 8 of 8 passed, i1903td 13 of 14, i1903tn 11 of 14, this wave 14 of 14 (`tables/passage-results.txt`).

## The standstill

i1903tn n: the Arms Warrior stood 3.1 yd from its place and 4.5 yd from the way's first point, and no walk led over the rest. After 45 s the passage was given up. Its pack is
carried into Nalorakk, so it was refused as a pull (`carry_waits`); every way to the next pull led past it, and a gather held for it with no end.

- `BotPassageRules::StandsAt`: a member that comes no nearer for 1.5 s counts as there within 6 yd of the point the party gathers at.
- `BotPassageOrders::GivePull`: when a passage fails or never begins, its pack's carry ends and the pack is the next pull.
- `BotPullApproach::ShutByCarry`: a waiting pack that shuts the last leg of a gather of which nothing fights ends its carry after 3 s.

## Not played

No member needed `StandsAt`, no passage failed and no carry was ended in the 14 keys. These rules rest on the unit tests of their conditions and on reading the code; what
`GivePull` and `EndsFor` do with a live route has not been seen on a server.

## Open

- Why the causeway takes 66 s. From +40 s on the party deals 2.03 M a second (1.66 before), in the first 40 s 3.29 (3.44 before). The Arms Warrior deals 784 k a second there
  (901 k before), cause unknown. The Bonded Beasttamer 245145 dies last in 7 of 14, once 13 s after the rest; without it the median would still be about 63 s.
- Why no walk led over the last 3 yd: both tries ended as `[here]`; the path's points are not in the events.
- World update diff: only spot readings of `server info` were taken (four during the keys: 2, 1, 1, 1 ms), so there is no median, p95 or max of it. As a stand-in the half-second member samples came late by
  1 ms in the median, p95 11, p99 38, max 718 ms (`tables/server-delay.txt`).

No guide line changed, so there is no guide patch.

Readers: `wake.py`, `pas.py`, `stand.py`, `warb.py`, `gap.py`, `beast.py` read an archive; `bag.py`, `lognear.py`, `shroudway.py` the cached logs; `last.py`, `share.py` need `i1903tn-causeway/readers`.
A Warbringer is a vehicle 245146 and its rider 245148, which die together: the record names four.
