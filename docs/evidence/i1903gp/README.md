# i1903gp: what a member must hold in a gather

Offline: replays of recorded gathers, no party staged. Rule: `DropLine` in `BotGatherProjection.h`; learning: `BotGatherCapacity.cpp` (`NoteLoss`, `NoteGain`, `LearnDrop`); column `bot_gather_incoming.other_drop`.

## The rule

A member other than the tank must hold `drop + UNHEALED_SEC * loss a second to the other creatures`.

- **drop**: how far one creature brings a member below its health within 5 s of its hit, shields and healing counted. The largest entry alive counts, +17% per further creature of that entry (`seeds.txt`). Other entries are not added: the worst drop by all creatures hardly grows with their number (`total.txt`).
- **quantile**: a fight worse than the value counts 4 times (`DROP_RISE`). About one fight in four of a Spirit of Hunger or Gatherer is worse. From 6 on, false alarms jump (`rise.txt`), because a Feast then takes a whole pool.
- **UNHEALED_SEC 3.0**: the lowest member misses 3.5-4.0 s of its loss over all seconds, 2.5-3.0 s with 8 and more standing (`lag.txt`).
- `other_spike` stays: it decides which creature is struck first, not who survives.

## Outcomes, 1013 gathers of +20 and higher (`outcomes.txt`)

| | first deaths missed | false alarms | members lost in gathers let through |
|---|---|---|---|
| half 0, drops of half 1 | 58 -> 35 | 16 -> 32 | 115 -> 52 |
| half 1, drops of half 0 | 56 -> 54 | 7 -> 6 | 125 -> 104 |
| all, the seeds | 114 -> 94 | 23 -> 35 | 240 -> 160 |

`DROP_RISE` and `UNHEALED_SEC` were chosen from the 27 pairs of `grid.txt`, which shows both halves, so no half is an untouched judge. Half 1 gains only 2.
Not foreseen by either rule: every first death at +24 without a Spirit (36), 10 of them of the tank in gathers of 8 and more.

The +24 reference's first gather lives with that log's own drops, by 3% (`margin.txt`); with our seeds it does not. `UNHEALED_SEC` 3.5 scores better on our outcomes and ends it.

## Party run 1's pull decisions (`decide.txt`, `plan.txt`)

| +24 | before | now |
|---|---|---|
| creatures chosen after the first gather, of 303 (recorded 121) | 209 | 230 |
| forced choices (recorded 18) | 3 | 1 |
| first gather, of 17 | 16 in all six parties | 9 in five, 14 in one |
| all 34 decisions: expected gathers with a death per 100 creatures | 5.75 | 5.85 |
| decisions of 12 and more with a Spirit | 5 | 8 |

+20: 800 of 824 before and now. The expected deaths are flat, not better. The recordings answer every +24 gather of 12 and more with a Spirit with a death (17 of 17), so the 8 are the weak point.

## The first gather at +24: the Spirit in it, or kept out

The projection keeps it out: with the Spirit a member ends at 33 s, at any healing up to 4 times ours. Without it 13 live.
Chances below are the recordings' first-death rates by creatures standing (`hazard.txt`), not the projection.

| to the end of route pull 12 | chance of a death in the first gather | members lost | seconds, deaths' cost in it |
|---|---|---|---|
| Spirit from the start, all 17 | 98% | 11.9 | 1006 |
| kept out, all 16, then alone | 68% | 9.6 | 949 |
| kept out, 13, then 3, then alone | 47% | 8.3 | 931 |
| kept out, at most 11 a gather | - | 6.6 | 830 |

Recorded: 475-1009 s. The walk between gathers is assumed at 25 s. The rates carry the parties' behaviour in the recordings.

## Gathers of 15-17 at +24

The rule chooses none: the largest is 14, without a Spirit. What it leaves out: loose creatures striking damage dealers (i1903gm) and stacked Rotten Ground (i1903gl), both fixed on their branches and absent from the recordings; and the tank's deaths to Matriarch swings.

## What the next party run should show

- `gather` telemetry, `incoming` rows: `other_drop` of the Spirit near 800-950k, Striker and Gatherer near 500k at +24. Values near 1000k mean the rule refuses every gather with a Spirit.
- First gather at +24: 9-14 creatures, no Spirit.
- A first death in a gather the projection let through at +24. In the recordings: 4% at 1-3 creatures, 13% at 4-7, 32% at 8-11 (14 of 44), 3 of 4 at 12 and more. **A gather the rule lets through is not safe at 8 and more**; lower rates would be the work of the other branches.
- Gathers of 12-13 with a Spirit: if they still end in a death, the rule is too loose there.
