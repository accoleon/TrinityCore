# i1776 - one order board for the kick, tactic, group cooldown and external planners

Before = the bots tip `fbeb8dbbb7` (binary banner `fbeb8dbbb7d0`). After = branch `slice/i1776`, code commits `3fbaffd788`
(board + lanes) and `8839e5b71b` (unit tests), binary banner `8839e5b71bb0`. The slice was rebased onto `fbeb8dbbb7`
(the bots tip moved only gear/stage/lfg files) before the after sides. Both sides ran on one slice stack, one after the
other, from the same data and conf.

## Unit tests
`unit-tests.txt`: `tests "[botkick],[botorder]"` 18 cases / 109 assertions pass; the whole suite 95 cases / 1286
assertions pass. `[botorder]` covers: one id sequence over four kinds, busy rule both ways, a kick order neither busy nor
blocked, a stun covering a kick need (Fired, Accepted before/after the deadline, Landed held / not held, other unit,
root), `other_order` cancel of an unfired kick, a stun never withheld because of a kick.

## Method
Config (slice `configs/bots.d/bots.conf`, no new key): `Bot.Debug.CombatMetrics=1`, `Bot.Debug.SpellHits=1`,
`Bot.Stage.SkipFinderItemLevel=1`, AutoLogin 2/2; side A `Bot.Dungeon.QueueWithoutPlayer=1`, `DungeonId=3051`,
`PartiesPerDungeon=16`; side B `Bot.Raid.Enabled=1`, `Bot.Raid.PartiesPerWing=5`, QueueWithoutPlayer 0, DungeonId 0.
Bots are staged from stage files only; the previous side's bots are logged out between sides.

### A - Sentinel of Winter (3208), 16 finder parties
Rosters a..o and q of `i1748e/dungeon-party.stage` (roster p failed to stage under load: 3 failed, 2 timed out, one
account shared with an online bot; it was logged out and replaced by roster q on both sides). `instance setbossstate 0 3`
on each tank once in. Scripts `i1748e/shroud2.py`, `wasted.py`, `refusals.py` (outputs `A-before/`, `A-after/`), plus
`scripts/cross_kind.py`. The setbossstate was sent after the Hoardmonger was already dead on the before side; on the
after side the parties stalled on the Hoardmonger (state 3 had come before the pull), `setbossstate 0 0` re-opened it.

| | before (run 2) | after (run 4) |
|---|---|---|
| kills | 16/16 | 16/16 |
| deaths | 0 | 0 |
| kill s (mean / median / range) | 51.5 / 49.8 / 44.8-64.9 | 50.8 / 50.8 / 43.5-59.2 |
| Winter's Shroud 1235829 bars | 54 | 43 |
| interrupted (pooled) | 39 (0.72) | 32 (0.74) |
| per-pull interrupted fraction min / median / max | 0.20 / 0.75 / 1.00 | 0.50 / 0.75 / 1.00 |
| doubled (two kicks one bar) | 0 | 0 |
| orders missed / expired | 0 / 0 | 0 / 0 |
| outcome rows not interrupted that are not a trailing `not-casting` | 0 | 0 |
| orders issued 79 refused (kick pulls table) | 79 / 11 | 72 / 8 |

Bounds: interrupted fraction 0.74 is inside the before pulls' spread (0.20-1.00); doubled 0; board missed 0; no death.
PASS.

### B - Raid finder Nek'zali (3470), five groups per side
`i1748a/nekzali.stage` x5 through `i1748i/scripts/multi_suffix.py`; fresh suffixes per set (before ua-ue, before2
xa-xe, before3 ya-ye, after va-ve, after2 wa-we). One extra before and one extra after set were run after the first
after set showed a well (below). Scripts: `i1748f/scripts/amani_control.py`, `i1748g/scripts/gcd_windows.py` +
`summary.py`, `i1748i/scripts/externals.py` (outputs per set directory).

| set | build | kills | deaths | Amani floor / well | covered rise->end | overlaps >=250 ms (order / rotation) | cooldown windows 2+ | outside a raid_cooldown window | externals / defect | busy overlaps |
|---|---|---|---|---|---|---|---|---|---|---|
| before | base | 5/5 | 0 | 60 / 0 | 0.852 | 4 / 1 | 0 | 2 | 18 / 0 | 1 |
| before2 | base | 5/5 | 0 | 72 / 0 | 0.890 | 1 / 0 | 0 | 4 | 22 / 0 | 0 |
| before3 | base | 5/5 | 0 | 66 / 0 | 0.847 | 3 / 4 | 0 | 1 | 28 / 0 | 0 |
| after | branch | 5/5 | 0 | 66 / 1 | 0.852 | 2 / 3 | 0 | 1 | 20 / 0 | 0 |
| after2 | branch | 5/5 | 0 | 60 / 1 | 0.896 | 4 / 1 | 0 | 2 | 16 / 0 | 0 |

Bounds: kills 10/10 after, deaths 0, windows with 2+ cooldowns 0 on every set (before2 has one window with 0 cooldowns), coverage 0.852 / 0.896 against the
before spread 0.847-0.890 (after2 is 0.006 above it), overlaps within the before spread, external defects 0. **Wells: 2 of
10 after pulls reached the Soulcoil Well, 0 of 15 before pulls. Bound "wells 0" FAILS on the after side.**

#### Trace of the two wells
- after i10 (encounter 78): Amani `...261509-0000000174` rises t=119.4 s at 50.9 yd, steps onto the floor t=119.8,
  `reached the Soulcoil Well at 3.5% health` t=144.8 s. Orders on it: three Intimidation tactic orders, last landed
  t=121.4 s. Between t=128 and t=144 s the whole party issued no tactic order, and no group cooldown or external order
  was on the board in that window (`Group.controller.order` rows between 285 and 312 s of the run, party of the pull).
- after2 i12 (encounter 85): Amani `...233` rises t=170.7 s, arrives t=195.7 s at **0.0% health**, 3 s before the kill
  (199 s). No order has target `0x233` at all; the same window holds one group cooldown (Tranquility by a healer,
  0.6 s) and no external.
- Board rules cannot have withheld an order in either window: `other_order` cancellations 0 (all after sets), tactic
  `refused` reasons carry no new reason, the busy rule only withholds a bot holding an unfired cooldown/external order
  (about 1 s per order; 15 group cooldown and 20-40 external orders per set) and none was open during i10's
  16 s gap. Both Amani arrive almost dead (3.5%, 0.0%): damage race lost by seconds, not a lack of control.
- The tactic planner's own gap (no order on a walking Amani 3 s after Intimidation) is the same code as before
  (Sweep, FireWindow and target choice are unchanged lines; diff `git diff fbeb8dbbb7 slice/i1776 -- BotTacticPlanner.cpp`).
- Tactic `expired` rows: after 3 in 10 pulls (Wing Buffet `-7 ms`, Entangling Roots x2 with the target 40-52 yd away:
  `out_of_range`), before 1 in 15 pulls (before3). The expiry rule is unchanged (`order.Tactic.DeadlineMs = FireAtMs +
  FireWindowMs`, Sweep line identical), so expiries exist on the base tip.
- Statistics: 2/10 vs 0/15 is p = 0.15 (Fisher, one-sided); earlier sets of the same fight on other tips
  (`docs/evidence/i1748*`: 0 wells in 4 sets of 5) also show none. I did not find a refactor cause; the bound is
  reported failed, as a not-proven chance (Blockers).

### C - cross-kind, every after-side `Group.controller.order` row
`scripts/cross_kind.py` (outputs `*/cross-kind.txt|json`).

| side | rows | id clashes across kinds | busy overlaps (unfired tactic/group_cooldown/external) | fired kick + landed stun on one cast | `other_order` cancellations |
|---|---|---|---|---|---|
| A before (old per-kind ids) | 4465 | 71 | 0 | 0 | 0 |
| A after | 4121 | 0 | 0 | 0 | 0 |
| B before / before2 / before3 | 1278 / - / - | 101 / 89 / 118 | 1 / 0 / 0 | 0 | 0 |
| B after / after2 | 1269 / 1155 | 0 / 0 | 0 / 0 | 0 | 0 |

order_id is unique per instance on every after side; no bot holds two unfired orders of the three kinds; the stun
rule never had to cancel a kick (no `other_order` row, as at Sentinel only kick and external occur, and the Nek'zali
stun orders land on Amani, not on a kick caster). The `other_order` cancel and the cover rule are exercised by the unit
tests, not by the server runs.

## Files
`A-before/`, `A-after/`: shroud2 `pulls.txt`, `trace.txt`, `wasted.txt`, `refusals.txt`, `cross-kind.*`.
`B-before/`, `B-before2/`, `B-before3/`, `B-after/`, `B-after2/`: `amani-control.*`, `gcd-windows.*`, `externals.*`,
`cross-kind.*`, `summary.txt`; `B-summary.txt` before vs after windows; `B-*.stage` the generated stage files;
`scripts/cross_kind.py`; `unit-tests.txt`. Raw windows: `RAW-WINDOWS.md`.
