# Subtlety Rogue: audit of every mechanic

`spells.md`: the 97 spells. `copies.md`: from which value each copy takes its share. `pairs.txt`: ratios and plain hits of set `yx` (before) and `new` (after). `audit-*.txt`, `hits-*.txt`: `mplus-compare`, key seconds 0 to 420.
Test: ten parties of run 22980036 at +21 to second 420, commit 9bddb29671e. Before: `i1903yx` run 3, 14 parties, the same seconds.

| defect | effect | before | after | log |
|---|---|---|---|---|
| 1271702 Deepening Shadows gone after a death (any aura that a passive one brings along by aura type 284/285) | Shadow Dances of 6.0 s | 124 of 1054 | 0 of 164; 12 Dances after a death: 7.6 to 9.3 s | none |
| 1264521 Find Weakness +10% on builders without Perforated Veins | too much | plain Backstab 11.0k, Shadowstrike in Dance 37.7k | 10.1k, 34.8k | 11.7k, 39.0k |
| 279043 Shadow Blades + 0.1 attack power | too much | auto attack x 0.334, bleed x 0.276 | 0.2375, 0.2375 | 0.2376 |
| 1309309 echo before armor, at the wrong strikes | too much on Physical hits, too many events | average 29.7k, 17,016 events in 14 keys | average 42.4k | exact sums in `copies.md` |
| 1269209 Backstab clone without Lingering Shadow | too little | 0 | in the script | 45 of 45 |
| 426593 critical chance fitted at 11.5% | none | 11.2% of 7,530 | 5% + passives and talents: 11.9% of 1,350 | 11.8% of 432 |

Damage per in-combat second, seconds 0 to 420: 0.89 of the log before, 0.91 after. The difference is within what parties differ by; most corrections lower damage.

## What the build's mechanics do not explain
In the same state (Shadow Dance or not) our plain hits stand at 0.85 to 0.92 of the log's, as the tuning and the shared 0.95 ask. The low mean ratios are the mix of the hits:
- Coup de Grace: strike to Eviscerate per combo point is the same on both sides. The log's Coup de Grace falls in Shadow Dance more often and takes the supercharged point (15 points, not 12).
- Shuriken Storm: ours strikes one or two targets in 42% of the casts, the log's in 18%.
- Auto attacks: the log counts misses as hits of 0. Without them the ratio is about 0.95.
- Secret Technique, Lashe Macabre, Eviscerate's clone: the state and number of casts.

## Open
- The clone of Coup de Grace deals 1.301 times its share: 597 clones in ten logs, also without Find Weakness. No source names it; the constant 1.3 stays.
- Smoke 441247: aura type 645 is not read by the core (5% less damage from Fazed targets).
- Flawless Form's five stacks of Coup de Grace: given on a Fazed target only; the text names no condition.
