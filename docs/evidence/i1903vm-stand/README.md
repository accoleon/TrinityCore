# i1903vm: the Volley's strikes and the stand under `melee_gate`

**Acceptance: fail.** One round of the wave was played (7 stairs, 7 ridge, on ad74bab5c0b); the other three were stopped because the
round had already failed the check. The head after it (8da3746eba9) corrects the gate rule; it passed the unit tests and was **not played**.

| check | round 1 (7 stairs, 7 ridge) | before |
|---|---|---|
| members struck by Poison Spear Volley | 1 member, 2 hits at one moment, 0 damage (Divine Shield), key pc 95.4 s; 56 casts | i1903uz 1 of 120 casts, uq 0/65, ul 0/98, uw 0/110, ux 1/117 |
| edge to the shape at the strike, 0.5 s samples | median 2.0 yd, least -6.6 (see "Read inside") | medians 2.0-2.3 |
| `melee_gate` spans over 5 s | 5 spans, 54 s, longest 18.4 s; 4 of them (47 s) at Sentinel of Winter | i1903uz 10 spans, 1070 s at Sentinel |
| deaths until the boss | 1 (stairs, pf 157.2 s), no wipe | i1903uw 2 in 14 whole plays |
| server stalls | none in 14 keys | |
| world update diff from the first second | median 1, p95 26, max 402 ms (73 readings, staging included) | |

Not measured: 28 plays, so no rate; the ridge's seconds against before (whole keys meet more packs of the same creatures than a staged ridge).

## Causes
- **Volley, i1903uz vd 1219.6 s (proved, corrected in da003b37199).** The Rogue left its circle, chased through the tank's, had its escape
  suppressed by `GatherWalksThrough` (judged by the way to the wait point) and then got a stale place order leading back through the circle.
- **Volley, i1903ux uh 1273.7 s (proved, corrected in da003b37199; no such case came up in round 1).** On a closed navmesh part every escape was refused;
  `floor.leave` then put the Rogue into another member's circle 470 ms before the strike.
- **Volley, pc 95.4 s (proved, NOT corrected).** The Paladin stood on a spot 2.9 yd above the ground beside it. The way out is 31 yd against a
  budget of 22 and was refused as `step_up`; `BotAI::JumpOutOfStrike` returns at once because the ground counts as `Open`. Dropping that
  guard is not shown to be enough: the jump carries about 7.7 yd and the circle's edge with the member's reach is at 7.5.
- **Melee gate (proved).** The gate found a place; the walk to it was refused for good because it begins inside Sentinel's notice. da003b37199
  allowed walks from inside but only 0.1 yd nearer; the way out bends 0.9 yd nearer first. 8da3746eba9 allows the bend while it stays 1 yd outside
  the aggro radius: all 62 points refused in round 1 pass it (offline). Why members run to that spot during the gather is open.
- **Death pf 157.2 s.** Holy Paladin, 966400 health, 12 yd from the tank: Searing Magma (Magma Totem) 6 ticks 603204, Primal Echo 4 hits 563149 in 6 s.
  Divine Shield was ready and not pressed; Divine Protection was not ready. Why it stayed at the totem is open.
- pf died again at 393 s, after the measured window: the bots of round 1 played on after the wave was stopped.

## Read inside without a hit
pa 178.7 and pb 182.1: a caster had died. pg 179.5 (Rogue) and pb 158.9 (Rogue): the cast ran and nobody was hit; not explained (`tables/inside-r1.txt`).
The logs show the same (`tables/volley-logs.txt`), so the reach used here may be too large.

## Same causes elsewhere
`tables/gate-before.txt`: 16 of 20 spans over 5 s, about 1120 of 1202 s, begin inside Sentinel's notice; no deaths. Magma Totem 2 spans, 48 s
(a creature's summon no longer counts as a sleeper; **no unit case**, needs a creature). Open: `repick` 25 s, Spirit of Hunger 9 s, Frostfang 6.9 s.
`tables/taken.txt`: abilities that strike our members off the tank over five times as often as the logs' players: only Putrid Burst 1245593 is
an avoidable one (0.08 hits a key, 0 deaths); the other rows are Blessing of Sacrifice and melee. The Volley: 1 hit in 19 logs.

## Files
`readers/` (run with `python3 -I readers/run.py READER ARCHIVE`), `tables/`, `vmr1-4.stage` (only the first was played), `RAW-WINDOWS.md`.
b4ebedd44c1 is slice i1903vb's stage code, taken unchanged.
