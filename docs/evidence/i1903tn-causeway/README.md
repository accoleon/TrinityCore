# The causeway's two Grizzled Warbringers, Earthquake's ground, the burst window at Loa Speaker Nanea

Den of Nalorakk, the `blood` party at +21, 14 parties (`set.stage`), from the first step to the end of Loa Speaker Nanea 244889.

**The wave ran on 1163bab8f2b. The head 1c58d830376 holds one more correction that no party has played.**

## Result: fail

| check | result |
|---|---|
| burst window at Nanea in 14 of 14 | 13 of the 13 that fought her; tnnn never reached her |
| Nanea median <= 90 s, longest <= 115 s | 81.4 s, longest 91.6 s (13 parties) |
| causeway median <= 62 s | 66.2 s (55.5 to 112.6), missed |
| second Warbringer dead <= 8 s after the first in >= 11 of 14 | 1 of 13 (8 s), median 13.5 s with 25 percent left, missed |
| stairs no longer than 60 s | median 57.6 s; 4 of 13 longer (60.4, 60.4, 62.3, 62.3) |
| >= 13 of 14 without a death, no wipe | no death or wipe up to Nanea's end; tnnn stood still after the stairs |
| no strike of Earthquake's ground on a member that had time to leave | one: tnnb's tank walked across a standing circle, 344,249 (17 percent), missed |

One death after the measured window: tnnh at 383.0 s, Holy, by an Echo of Nalorakk 247301, Spectral Slash 1255577, a tick of 1,602,398 at full
health; nothing stood ready: Divine Protection 498 was due in 8.1 s, Divine Shield 642 in 12.9 s, no external.

## Why the causeway missed

The levelling of two alike enemies (`BotPriorityEnemy::Level`) never ran on this pair. Both Warbringers are on the guide's focus list
(`bot_dungeon_focus`, map 2825), and `Pick` returned the focus pick before it reached the rule. `tables/orders-wave.txt`: the party's priority enemy
changes from one Warbringer to the other only at the first one's death in 11 of 13 parties; in tnnd and tnnm it also changed once at 12.5 and 12.9 s. The unit test had two alike enemies without a focus, so it passed.
1c58d830376 applies the rule to the focus pick and has a case for it.

What got shorter against i1903td (median 24.7 s to 13.5 s, 42 to 25 percent left) is therefore not this rule's. The base's correction that tank and healer
strike the healthiest enemy had not been played before and is the likely cause; nothing here isolates it.

`tables/level-estimate.txt` replays the damage as dealt with the rule's choice: the second dies a median 2 s after the first and the pair is dead at 61 s, not 64.9 s.
It is an estimate: it moves the dealers' surplus without the time a turn costs, and leaves the area damage as it was. The causeway also ends with its last
creature, not always a Warbringer.

## The stored logs

- Causeway, 18 logs (`tables/causeway-logs.txt`): in 10 the second Warbringer has 36 to 57 percent left when the first dies and lives 24 to 44 s more, the route's
  own 26968381 (+24) among them: 37 percent, 26 s. In the other 8 it has 3 to 25 percent left and lives 3 to 14 s more, once 30 s: their dealers share themselves
  out or turn between the two. The asked 8 s is stricter than the route's own log. (The message of 1163bab8f2b says eleven logs, and 3 to 12 s; these are the counts.)
- Earthquake 1247366, 196 strikes (`tables/earthquake-logs.txt`, `earthquake-aura-logs.txt`): no aura 1247367 before 1.52 s after a landing (33 of 37 gains at
  1.52 to 1.62 s, the rest in other circles), the first tick 1.0 s later, so 2.5 s after the landing. The script had 0.5 s and 1.5 s. Casts in flight: 15
  finished (0.04 to 0.69 s left, one 1.29 s), 15 broken off.

## What changed

- `BotPriorityEnemy::Level`: of two alike enemies in each other's cleave the one that leads by more than 6 percent of maximum health, and has the most of the stand, is struck.
- `BotHazard::FinishesCast`: a cast in a hazard is finished when the member is out before the strike, or when the forecast leaves it alive.
- `at_den_of_nalorakk_earthquake`: the ground arms 1.5 s after its landing, not 0.5 s. This makes an enemy ability later, and so easier: it rests on the logs above.

In the wave 8 casts were finished in Earthquake and 15 broken off; no member that finished one took a tick (`tables/passages-and-ground.txt`). With the ground armed a
second later, the wave does not show which of the two changes did that.

## Open

- tnnn: the Shroud passage before pull 32 ended `too_long` after 45 s. The Arms warrior stood 3.1 yd from its gather place on the slope and got no walk
  (`blocked`, caller `passage`, five times). Afterwards every approach was `no_way` past the sleeping Loyal Saberfang 12197001 and the party stood still for good.
- tnnb and tnnh: the same passage was `woken`; both fought 5 more creatures first (causeway 111.7 and 112.6 s). i1903td: 1 of 14.
- The Bonded Beasttamer 245145 stood 11 to 26 yd from the tank early in i1903td and often outlived the pack; not worked on.

Readers: `cw.py` (needs `i1903td-stairs/readers`), `named.py`, `torders.py`, `levelsim.py`, `passage.py`, `quake*.py`; `rawlogs.py` reads the cached logs.
