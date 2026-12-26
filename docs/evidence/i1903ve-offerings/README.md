# Den of Nalorakk: the six offerings, their order and who fetches them

Fourteen +21 keys at once from the entrance to second 400: nine of route `log-22980036` (xa-xi), five of `blood` (ya-ye). The wave ran on 642a8583bd7. Two corrections made after it (38e72182180) are compiled and
unit-tested, **no key has been played with them**. "Before" is `i1903um-fishing`.

**Result: fail.**

| check | result |
|---|---|
| boss at 250 s or earlier, median, `log-22980036` | no: 293 s with the wiped key counted last (239-322), before 280 |
| the same, `blood` | yes: 235 s (216-322), before 246 with three keys |
| 12 of 14 within 290 s | no: 8 |
| nobody stands longer than 10 s for an offering | no: `none` rows in xb, xd, xf, xg, xh, yd (`tables/plan.txt`), longest in yd, 200 to 276 s |
| no refused click | yes: 0, before 7 rows |
| no creature off the route because of an errand | yes; xi and yb fought some, no errand began it (`tables/offroute.txt`) |
| no wipe | no: xi, second gather |
| 13 of 14 without a death, none on an errand | yes: only xi lost members, none on an errand |

World: `tables/world-tick.txt`. The minutes ending at 93 s and from 284 s on had 3 300 to 8 400 updates against 22 500 to 26 700 in the others, with a longest update of 573 ms, at a host load of up to 61:
the server was short of time there, so the wave's seconds are not clean.

## What the logs do (`tables/log-plan.txt`, 36 logs)

- `log-22980036`: berries at 15 s; nothing between the gathers. The Holy Paladin takes both barrels as the second gather ends (188, 192 s), Arms and Elemental leave for the pools at 186 s, the tank draws the carried pack from
  198 s, the Rogue takes the barrel beside it at 209 s, drawn off it by then. The healer places all six (209-226 s) while the tank holds the pack. Boss 238 s.
- Logs that go the way of `blood` take two barrels between the gathers (about 80 to 110 s).
- The sixth offering is in hand 29 s before the boss in the median of the 14 logs in which all six are seen (1 to 48 s). The reader dates pools by silence near them; in the other logs a pool is not seen.
- Of the 15 pool stays seen, 8 lie in the last seconds of a fight or in one, 7 between fights. **"Pools first, while there is peace" is refuted as an order**: they are taken as the second gather ends, beside the barrels, not before it.

## Where the 42 s came from (`tables/parts.txt`, medians of `log-22980036`)

| | i1903ub | i1903um | this wave |
|---|---|---|---|
| second gather cleared | 179 | 178 | 181 |
| sixth in hand | 212 | 254 | 255 |
| last placed | 214 | 261 | 262 |
| boss | 238 | 280 | 290 (8 keys) |

All of it lies between the cleared gather and the sixth offering; the gathers are not longer, so neither the absent members' damage nor the newer commits show there. In the keys:

- the tank stood 45 s (rf) and 41 s (ri) before the carried pack, waiting for damage dealers that were at the urns already;
- the errands to the pools began 5 to 6 s late (ra, re, rf) while the tank waited for the healer's mana;
- refused clicks: beside lasting ground a member clicked from 7 to 8 yd, the click reaches 5 yd. Every refused click lay at that distance. In ri it closed the last barrel for 30 s;
- a broken use whose pool could not be fished again in the carried pack's fight (rd, sa).

## Changes in the wave

1. The covered click stays inside the click's own range. **Shown**: no refusal.
2. The carried pack is drawn without the damage dealers that are away for its gate. **Shown**: the stand reason `pull` lasts 5 s or longer in no key (45 and 36 s in rf and ri), but see below.
3. The healer places while the tank holds the pack and nobody is under 75 % health; a spawn goes to the member that is there sooner (7 times).
4. Members leave while the tank waits for the healer: the first pool errand follows the clear by 0 s in the median (4 before).
5. One reserve for a use that needs peace; a pack not yet drawn is left while such a use is open (2 times, 21 s in xh).
6. The members go to the boss's floor 4 s before the tank leaves. **No gain shown**: 22 s from the last placing to the boss, 20 before.

## What went wrong in it

- Change 2 opens the carried pack 1 to 2 s after the clear, while one or two creatures of the second gather still live. The rule for uses that need peace took that fight for the carried pack's, and the pool errands were
  dropped as the pack was opened: xc, xf, xg, xh, ya, yc, yd. In xf and yd nobody could fish until the carried pack was dead. In xb, xg and xh the tank fished a pool itself while the party stood.
  **Corrected after the wave**: the last creatures of the pack before do not count as a fight that lasts; the puller leaves such a use to a damage dealer for 20 s. Not measured in a key.
- xd: a pool use broken after 11 s, nobody out of combat to repeat it: boss at 322 s.
- xc: the tank stood 10 s behind dangerous ground on the way to the boss, then took 19 s more.

## Deaths (`tables/deaths.txt`)

Only xi: Holy 184.5 s (Razor Dive six times, 906 k in 6 s, 2 yd from the tank, Divine Shield 69 s and Divine Protection 18 s from ready), then Elemental 190.7, Arms 192.1, Subtlety 195.6, Holy again 218.1, Blood 228.1.
Forbearance is not in the rows. The party had Spirit of Hunger 11000565 in the fight from 128 s, first at the healer.

## Fights off the route in i1903um

rd, ri and sc: no errand was open when they began (the errands before them are the berries only). In rd the walking Spirit of Hunger 11000565 took the healer at the stand; in ri the tank itself drew 11000594, 11000600 and 11000601.
They lie in how the gather is led, which slice i1903uy changes. sa: the tank walked 16 yd past the Territorial Matriarch 11000551 on its way to the next pull.

## Open

- Whether the two corrections after the wave bring the sixth offering forward. xe (239 s), whose errands were not dropped, shows the order can work; it is one key.
- Why five barrel uses ended without a count after 0.9 to 2.7 s.
- The 22 s from the last placing to the boss; the logs have 12 to 15 s mostly. About 15 s of ours are the avatar's walk, its meal and the boss's waking.
