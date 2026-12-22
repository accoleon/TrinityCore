# Party damage by creatures alive, +24 Den of Nalorakk, up to The Hoardmonger (item 1903)

An offline run: no party was staged, so nothing here shows the fixes in a fight. Reference: mplus-ref 26582959 (+24, `Rq8vjW6TXLaMwYPA#1`) and six
other cached timed runs (+25, +23, +22, +21, +19, +18). Only 26582959 has a Feral, Outlaw and Brewmaster; Arms is in six.
Ours: the +24 parties of four archives (`RAW-WINDOWS.md`), all on builds older than the reviewed fixes of the merged tree.

Run a reader here with `PYTHONPATH=. uv run --no-project --with 'click>=8.5,<9' python3 X.py`; its output is `X.txt`.

## Result

- **Our damage per creature count is not the main gap at the sizes we pull.** The references pull all trash before the boss in two gathers; we
  fight 3 creatures on average (they 7-10) and spend 43-54% of combat with one or two alive (they 4-14%).
- The capacity model's exponent 0.6 is right. What it lacked is the factor of the major cooldowns.
- The fixes shorten our fights up to The Hoardmonger by about 5% in the replay. **That does not bring the key in time.**

## The curve (`curve.txt`, `curvefit.txt`)

Party damage, M a second, by creatures alive:

| alive | 1 | 2 | 3 | 4-5 | 6-7 | 8-10 | 11-14 | 15+ |
|---|---|---|---|---|---|---|---|---|
| ours, pooled | 0.69 | 1.08 | 1.44 | 1.89 | 2.52 | 2.46 | 2.57 | 2.09 |
| reference +24 | - | 0.51 | 0.88 | 1.11 | 0.86 | 2.67 | 4.14 | 5.72 |
| +25 | 0.20 | - | 0.83 | 0.49 | 1.61 | 2.89 | 5.32 | 9.56 |

The references' low counts are the draw, their high counts the burst at the stand, so a plain fit gives them 1.1-1.6. With the draw left out and the
damage dealers' major cooldowns as their own term, D = D1 n^a (1 + b x), x = share of the three running:

| | windows of 3 s | a | D1 | b |
|---|---|---|---|---|
| ours | 14088 | 0.62 | 0.55 | 0.97 |
| reference +24 | 71 | 0.76 | 0.36 | 1.43 |
| references, all | 383 | 0.90 | 0.32 | 1.12 |

The reference fits rest on few windows, and the six others have no Feral or Outlaw, so their x is Avatar alone. The 0.4 of whole pulls is the draw and the tail, not the exponent.

## Pulls (`pulls.txt`)

| most alive at once (ours, median) | fights | health | s | tail at 1-2 | M/s | deaths |
|---|---|---|---|---|---|---|
| 3-4 | 192 | 67M | 51 | 26 | 1.32 | 0.10 |
| 5-6 | 273 | 96M | 57 | 17 | 1.65 | 0.15 |
| 7-9 | 70 | 154M | 83 | 8 | 1.61 | 0.96 |
| 10-13 | 30 | 189M | 82 | 11 | 2.23 | 1.03 |
| 14+ | 8 | 88M | 54 | 0 | 1.65 | 2.12 |

Reach is not a cause: with 7+ alive the party hits 97% of the living within 1.5 s (reference 98%), a melee area spell 89% (82-94%) (`reach.txt`).

## Causes, ranked

Per spec at 7+ alive after the draw, k a second, ours / +24 reference (`big.txt`).

| cause | size | state |
|---|---|---|
| pull size: healing, not damage, refuses the larger gather | mean 3 alive against 10 | healer runs (i1903es); overlapping pulls (i1903ex) |
| Feral 724 / 1373: Rip 248 / 572 ticks a minute, Rampant Ferocity and finishers follow | -650 | Rip's duration after Primal Wrath: i1903ds, in the tree, not in the archives |
| Outlaw 573 / 976: 62 / 91 casts a minute, Blade Flurry 342 / 615 | -400 | i1903dr, in the tree; i1903ek |
| strikes on a low creature leave a tail of one or two | 5% of the fight time | **fixed here** |
| Arms 889 / 1029: Heroic Strike 1.8 / 41 | about +20 net of the Slam it replaces | **fixed here** |
| Arms area hits above 5 or 8 targets too large | ours too high | **fixed here**, lowers our damage |
| Void Eruption 1310209 and Acidbrood Scourge 1310088 fall with the count in the logs (5.7k to 4.6k; 7.7k to 5.9k), ours do not | small | open: their tooltips name no limit |

## Changes

1. **Fervor of Battle** (`spell_warr_fervor_of_battle`): the Slam a Cleave casts is Heroic Strike 1269383 while Master of Warfare 1269391 is up, and
   spends it. Logs: 94 of 212 such strikes; ours 0 of 4191 (`heroic.txt`).
2. **Square-root limits** from the tooltips: Reap the Storm 446005 (8), Concussive Slam 1300660 (5), Dreadnaught 315961 (5).
3. **Strike target**: in a chained pull the creature with the most health instead of the least, changed after 4 s when another has 1.5 times its
   health. Outside a chained pull the same for a party of bots only in a running keystone, among creatures within 8 yd of the tank. Controller orders keep
   precedence. The references' strikes go to creatures at 1.03-1.41 times the pack's mean health, ours at 0.92-1.09 (`focus.txt`). 4 s and 1.5 come
   from the replay `focus_switch.txt`: a lower ratio gains nothing and only adds changes.
4. **`BotGatherCapacity`**: strikes on the largest creature; the damage dealers' cooldowns ready at the stand (gain 1.0, mean share 0.34, 20 s, from
   `curvefit.txt`). New field `burst_ready` in the `decide` row.

**Tried and withdrawn: holding major cooldowns for the larger fight ahead** (gate `burst_waits`, reverted). We cast 31-54% of them with 0-2 creatures left,
the references none, which looked like the largest cause. But a cooldown multiplies a member's damage by a similar factor at any count (`gain.txt`:
Feral 2.1 at one creature, 1.9 at ten; Outlaw 1.7 and 2.3; Arms 1.6 and 3.1), so time in combat counts: the gate made 89 replayed parties 2.4% slower.

## Gather sizes (`gather_sizes.txt`)

Median +24 party. The reference takes route pulls 1-8 in one gather.

| healing | pulls 1-8, before and after | projected s, before / after | pulls 10-12 | s |
|---|---|---|---|---|
| 153k | 3, 7, 7 creatures; with no cooldown ready 3, 7, 5, 2 | 280 / 226 | 10, 3, 4 | 266 / 213 |
| 204k | 5, 5, 7 | 280 / 224 | 10, 7 | 212 / 161 |

**The correction does not make the gathers larger**; it shortens the projected fights, which the model puts entirely on the strikes (30%), more than the replay below.

### Spirit of Hunger's spike (the finding of i1903ex; `spirit.txt`, `spike_rule.txt`, `candidates.txt`)

- It is an attack every member takes: Feast of Misery 1238687, five ticks on the whole party. In all seven logs each cast is finished; the four members other
  than the tank take 1.29M (median, after absorbs) in 5 s at +24, ours 1.20-1.36M. The seed 1.337M is right. It is neither a tank's attack nor avoided.
- The test asks for that and 5 s of the other losses in the pool **without the healing of those 5 s**. Counting it moves the first refusal later
  (50 s to 97 s at 153k healing, 45 s to 66 s at 204k), but the same candidate is refused: the pool drains because the healing misses the need.
- On 564 recorded gathers it passes 10-15 more of 445 clean kills and 2-4 more of 56 that were lost or cost three deaths. **Not changed**: it alters no gather
  above and a loss costs more than a smaller gather. Open for the healer's work.
- `ProjectFight` still starts members at maximum health; i1903ex's `poolsNow` covers its overlap path. No signature changed here, so the two should merge.

## Projection (`projection.txt`)

Recorded fights replayed with the fitted curve, 89 parties. The rule governs 15% of the damage: strikes are 27%, and controller orders hold 35-48% of
the damage dealers' target time (`target_reasons.txt`).

| | recorded | replay before | after |
|---|---|---|---|
| i1903dd run 5, fights to the boss | 732 s | 808 s | 762 s |
| i1903df run 3 | 682 s | 738 s | 709 s |
| all parties, ratio | | 1 | 0.946 (0.885-1.021) |
| after The Hoardmonger, exponent 0.66 | | 1046-1070 s | 1025-1049 s |
| after The Hoardmonger, exponent 0.4 | | 1324-1348 s | 1288-1312 s |

The Hoardmonger must then die by 872-896 s or 609-633 s. i1903dd run 5 needs 1197 s; 5% of its fights is about 40 s.

Assumptions: the damage does not depend on the target, every creature is in reach, no deaths, pull sizes as recorded. The replay is 8-18% slower than the
recording before any change, so only the ratio counts. Left out: Heroic Strike, the target limits, every reviewed fix the archives lack.

## What a party run can check

| number | now | expected | command |
|---|---|---|---|
| combat seconds with 1-2 alive, before the boss | 43-54% | lower | `focus.py` with the run added to `ARCH` in `pack_lib.py` |
| strikes' health over the pack's mean, Outlaw / Arms | 0.93 / 0.99 | above 1.0 | the same |
| target reasons `chain_most_health`, `pack_most_health` | 0 | present | `target_reasons.py` |
| Fervor of Battle strikes that are Heroic Strike | 0% | about 40% | `heroic.py` |
| damage held at the threat ceiling | 2-6% of combat | not above | `holds.py` |

Cannot be shown offline: whether the tank keeps threat when three members strike a creature it does not, and whether the pack living longer (2-5% more
creature-seconds in the replay) costs deaths.
