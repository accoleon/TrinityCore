# The Stormbound Mystic that stands off the pack, Den of Nalorakk +20

Wave: 12 parties of `set.stage` (8 on route `blood`, 4 on 24953478) on code 6b885aad3af9. It does not decide: 6 Arc Lightnings were begun 30 yd or more
from the tank, the check needs 10.

| Arc Lightning 1297778, same gathers | before (38 and 7 keys) | wave (8 and 4 keys) |
|---|---|---|
| `blood`, 30 yd and more from the tank: begun, completed | 36, 16 | 5, 1 |
| 24953478, the same | 3, 3 | 1, 0 |
| both routes, under 30 yd: begun, completed | 213, 4 | 60, 0 |

Nobody died in the window. Two died after it, at Loa Speaker Nanea (`tables/deaths-wave.txt`). No Healing Breeze and no Frigid Roar was begun in the
wave: the rule for them has its unit test only.

## Cause (`tables/far-before.txt`, `tables/log-mystics.txt`)

- **At the stand** (17 of the 40 far casts, 8 completed, 4 of the 5 traced deaths): the second Mystic casts from its own place 34 to 48 yd off and is in range
  to go on. In 16 the tank walked its pack to a Bonded Beasttamer 14 to 21 yd off, in the last it gripped one:
  a caster farther than 25 yd was never walked to, and Death Grip reaches 30.
- **On the carry** (23, 11 completed, 1 death): the Mystic follows, stops for each cast, and falls 20 yd and more behind. Where the tank pulled in that time,
  it pulled a Bonded Beasttamer.
- **Logs**: in 18 of 23 the tank is within 8 yd of the Mystic 2 to 8 s after the pull. It walks to it, or an interrupt or a stun ends the first cast and the
  Mystic walks in. The carried Mystic: in three of four the tank tags it from 30 to 43 yd and runs on ahead of it (one of the three still
  let an Arc Lightning through); the Blood Death Knight
  grips it twice and interrupts its first Arc Lightning.

## Change

The tank's pull and its walk take the caster of a grave cast first, up to 50 yd off; the pull is kept while that one is out of its range. A caster that stands
20 yd or more off the stand is walked to by its kicker as for a grave cast. A walk over 8 yd is made only past nothing unpulled and not into a ground area. An
open heal or control goes before an expected damage cast, except one that costs three members' health or more.

## What the wave shows of it

The tank walked to a Mystic 25 yd or more off 5 times (never before) and gripped 4. It still took a Bonded Beasttamer first in most stands
(`tables/tank-choices.txt`), and the median time until the second Mystic of `blood` is by the tank stayed 15 s.

## Open

- **The cost is too low.** 29 of 62 orders for an expected Arc Lightning cost under 0.8, so the Mystic often did not count as grave. Read in the code, not
  traced: `KickNeedCost` without a timeline entry counts area casts and the target of a cast that runs. Arc Lightning has one target and three jumps, so
  expected beyond the timeline it is worth 0.3, and `KeptAhead` keeps no interrupt for it.
- **The carry.** Instance 2, 293.2 s: completed, the members 40, 51 and 58 yd off, the Elemental Shaman's interrupt on cooldown. No member is made to stay
  near the Mystic.

The parties were grouped one after another, 51 s each, so the first keys ran while the last were grouped; all 60 bots were made and geared before.
