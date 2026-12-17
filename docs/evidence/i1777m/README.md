# i1777m: chained-pull gather in the reference's first-hit order; chain 21 takes the reference pull 2 Tender pack (item 1777)

Base bots 6229b77611 (slice/i1777l landed). Staging: `docs/evidence/i1748a/dungeon-party.stage --suffix a` / `--suffix b`,
slice bots.conf as rounds 1-2 (QueueWithoutPlayer 1, DungeonId 3051, PartiesPerDungeon 2, AutoLogin 0/5,
SkipFinderItemLevel 1, CombatMetrics 1, SpellHits 1). Two parties at once per side, before and after one after the other
(two builds). Scored with den_ref.py (i1777l's, plus a spawn id on each late line and a `pairs` list in --json; the
scoring is unchanged).

## Change

- `ChainGatherStep` walks to the first creature of `run.ChainOrder` (the chain's spawns in `ordinal` order, filled in
  `ChainBegin`) not fighting the party yet; creatures of the committed pack outside the chain follow, nearest first.
  `Group.pull.chain` `target` row per gather target (order index, distance, seconds).
- `chain_order.py`: spawn-level pairing (den_ref.py's rule) gives each chain spawn its reference first hit; the order is
  that first hit where the walk from the chain's begin point is no longer than the reference's own route (its approach
  from the previous reference pull plus the walk through the pull), else nearest first from the begin point
  (`chain-order.txt`). Reference order kept: 51, 52, 61, 62, 71, 72, 111-114. Nearest kept: 11 (416 vs 243 yd),
  12 (202 vs 185), 21 (410 vs 245), 81 (345 vs 240).
- Chain 21 takes 11000594, 11000600, 11000601, 11000603, 11000620, 11000622, 11000625 (Tender/Gatherer/Spirit at
  4120-4146, -5070..-5127): the reference's pull 2 pack. Our runs never killed them, so den_ref.py paired the reference's
  pull 2 Tenders/Gatherer to 12195000/02/15/27, 348-429 yd away in chain 51's valley: the "second pack at 35 s" of round 2
  was that mispairing, not a seam of chain 21.
- The migration 2026_12_17_01 edited in place to the new 118 rows; the reordered `pull` lines
  (`den-of-nalorakk.pull-lines.guide`) compiled with tools/dungeon-guide against the slice world DB give the same rows.

## Results

| | before (focus, i1777l r2) | before (this slice, stopped after pull 8) | after |
|---|---|---|---|
| run time a / b | 1249 / 1308 s | - | 1255 / 1287 s |
| deaths, wipes | 0, 0 | 0, 0 | 0, 0 |
| late past 1.33 (pull clock) | 31/212 | 31/199 | 42/220 |
| late from the own pack's first hit | 11 | 9 | 16 |
| time ratios in band | 12/14 | - | 12/14 (median 0.93) |
| damage by target in band | 69/72 | - | 62/72 |

Per pull late a/b: before (slice) 1: 2/8, 2: 8/9, 8: 4/0; after 1: 4/3, 2: 8/8, 8: 9/10; 5, 6, 7, 11: 0.

## Why

- Pull 8: every late pair dies inside its allowance measured from chain 81's own first hit (`own-clock.txt`, 0 of 9/10).
  The pull clock starts at chain 71's pack: 12195070 (Glacial Revenant, creature_formations member of 12195069, chain 71)
  dies in chain 71's fight, and den_ref.py pairs it at 47.5 yd to the reference's pull 8 Revenant (12195085, killed in
  chain 81, is left unpaired). The late count of pull 8 is that pack's length (20-34 s), not the gather or targeting.
- Pull 2: the tank enters chain 21 from the north (after chain 52; the reference came from pull 1 in the south-east),
  so the Yearlings the reference hit first are the far end: first hit 16-21 s after the pull's first hit. The reference
  order from that begin point walks 410 yd against the reference's 245, so the order stays nearest first. The joined
  pack replaced 4 mispaired late pairs with 3-4 real late ones (11000594/600/622/625) and lengthened the gather
  (22.8-24.1 s from 15-18 s).
- Fix left: the route order chain 11 before chain 21 (reference pull 1 then 2), so chain 21 begins beside the Yearlings.

Files: `chain_order.py`, `chain-order.txt`, `den-of-nalorakk.pull-lines.guide`, `before-partial-ref.{txt,json}`,
`after-ref.{txt,json}`, `before-partial-gathers.txt`, `after-gathers.txt`, `own_clock.py`, `own-clock.txt`,
`own-clock-totals.txt`, `unit-tests.txt`, `RAW-WINDOWS.md`.
