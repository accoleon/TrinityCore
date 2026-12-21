# i1903cq: the Brewmaster's first +24 stand against the reference (item 1903)

Base: slice/i1903co (325897658e7). Staging: i1903co's `den-key24.stage` / `den-key2.stage` (copies here) with fresh suffixes,
no GM command; nine +24 parties and one +2 copy per wave, staged one after another (the stage runner takes one file at a
time). Reference: mplus-ref 26582959 (Warcraft Logs Rq8vjW6TXLaMwYPA#1, +24). Before = i1903co `after/` (run 8, qa-qi, ra-ri).

| set | run_id | build | parties |
|---|---|---|---|
| `run4/` (wave 1) | 4 | d05c2b08247: monk scripts (Gift of the Ox / Gai Plin heals keep proc events, Stagger clears by Niuzao, Quick Sip, Mantra of Purity written) - the rotation rows were still the old ones (the DSL needs `compile_dsl.py --migration`) | sa-si, sj (+2) |
| `run5/` (wave 2) | 5 | 113f7377839: + Brewmaster rotation (no Celestial Infusion over its shield, Black Ox Brew after it, Fortifying Brew 20 s into a stand, Leg Sweep at a stand only with 10 enemies in 6 yd) + `stand_pack` row | ta-ti, tj (+2) |

Readers (here): `tanktl.py` (per-3 s tank timeline), `poolbal.py` (Stagger pool balance), `absorbs.py`, `ci.py`/`ci2.py`
(Celestial Infusion per shield), `legsweep.py` (incoming around the stand's first Leg Sweep), `compaction.py` (stand_pack
rows), `tankpos.py` (the reference tank's positions, the coordinator's reader). Outputs: `run4/`, `run5/`, `*-i1903co-run8.txt`.

## Stand survival (route.py, +24 parties; +2 copies excluded from nothing - route.py pools all ten)

| | before (i1903co run 8) | wave 1 | wave 2 |
|---|---|---|---|
| tank health at the stand (median) | 89% | 56% | 78% |
| members alive +15/+30/+60 s | 4.29/2.93/0.36 | 3.80/2.80/1.00 | 4.40/2.90/0.50 |
| tank alive +15/+30/+60 s | 13/14, 11/14, 1/14 | 9/10, 8/10, 2/10 | 9/10, 8/10, 1/10 |
| route pull 10 reached | 16/18 | 8/10 | 5/10 (cut at ~24 min) |
| first wipe at route pull 1 | 18/18 | 8/10 | 9/10 |

## Tank terms, stand -3..+29 s (survival --window gather:1)

| term /s | reference | before | wave 1 | wave 2 |
|---|---|---|---|---|
| effective health loss | 155.5k | 272.6k | 51.4k | 67.0k |
| Stagger cleared share | 0.76 | 0.63 | 0.84 | 0.83 |
| Celestial Infusion absorb | 80.1k | 44.2k | 41.1k | 40.9k |
| Elixir of Determination | 40.2k | 28.5k | 41.1k | 38.9k |
| Celestial Fortune | 71.5k | 46.1k | 42.3k | 42.5k |
| Refreshing Drink | 25.8k | 11.7k | 11.6k | 9.9k |

Stand -3..+55 s: effective loss reference 109.0k, wave 1 129.6k, wave 2 171.7k.

**The 1.75x effective loss was mostly the measure.** The reference's cleared amount is everything that leaves the pool
other than its ticks (Niuzao's 40% share of each tick - the reference ticks carry `unmitigatedAmount` 1.67x their amount
while 132578 is up - Quick Sip and Mantra of Purity included); ours counted only Purifying Brew rows, so those drains
counted as health lost. With the three written as `stagger_cleared` rows (spell 132578, 388505, 451253) our first 32 s run
at 51-67k/s against 155.5k. Per 10 s (wave 1): ours takes 0.76-0.94x the reference's health removed and incoming in
+0..+30 s; at +30..+40 the reference's pack is dying (incoming 1.03M/s) while ours holds 1.41M/s, Niuzao has ended and the
party is dying (healing received 0.69x): the deaths are the pack outliving the stand.

## Per source

- **Purifying Brew**: ours 17.1 cpm against 9.9 (i1903co census); the clear is 60% of the pool, the same as the reference's
  tick ratio after a purify (0.34-0.57). Not changed.
- **Celestial Infusion**: shield 450-575k on our build (`Celestial Infusion 1241059: ... absorbs N (attack power A)` debug
  line: AP 5000-5900, 92-100 x AP) against the reference's 650-700k used up per cast (AP 4800-6400 in its casts, ~120-130 x AP):
  a ~1.35x multiplier the talent audit and DB2 do not name (open). Ours cast it over its own shield (158 of 715 casts
  refreshed a live one before); with the `has_aura(1241059)` gate wave 2's exhausted shields median 451k. Half of ours expire
  unspent (16 s) at ~190k: cast out of the stand at low damage.
- **Black Ox Brew / Fortifying Brew / Niuzao**: before: Fort, BoB, two Celestial Infusions and Niuzao in the stand's first
  5 s (`tank-cooldowns-stand.txt`); the reference: Niuzao +0, Celestial Infusion +1/+11.6/+24.4, BoB +15.6, potion +27, Fort +29.
  Wave 2 still casts BoB at +0..+2 (Celestial Infusion was on cooldown from before the stand, so the gate holds) and Fort at
  -4..+8 in several parties (the 50% health and `pull_gather == 2` before `stand_ms` paths).
- **Celestial Fortune**: 42k against 71.5k. Gift of the Ox's heal now casts with proc events (deferred out of the damage-taken
  proc); no measurable change. In this core `TRIGGERED_DISALLOW_PROC_EVENTS` only stops nested procs, so Gai Plin already
  procced it. Open: the chance (`GetUnitCriticalChanceDone(BASE_ATTACK)`) against the reference's ~31% implied.
- **Refreshing Drink**: ticks 28.5k raw (4.0 x AP) against the reference's 40-47k: the same ~1.4x gap as Celestial Infusion.
- **Gift of the Ox, Leech, Vital Flame, Elixir of Determination**: within 0.7-1.0 of the reference (Elixir at parity).
- **Potion**: 2-3k/s against 19.2k (the reference drinks at +27 s).

## Leg Sweep (deviation from the reference, which casts none at its first stand)

`legsweep.py`: incoming per s in the 3 s stun window against the 3 s before and after the stand's first Leg Sweep.

| | cast at (median s from stand) | stun / before | stun / after | attackers in the window |
|---|---|---|---|---|
| before (i1903co, ready) | +0.7 | 1.24 | 0.61 | 3-13 |
| wave 1 (old rows) | +0.5 | 1.48 | 0.58 | 4-14 |
| wave 2 (10 enemies in 6 yd) | +3.4 | 0.79 | 0.52 | 3-9 |

Gated, the stun lands on the stacked pack (stun window 0.79 of the seconds before it); tank survival at +30 is the same in
both waves (8/10), so the gain does not show in survival yet.

## Compaction (wave 2, `run5/compaction.txt`)

Ours within 8 yd: 2/17 at +0, 12/17 at +4, 15-16/17 from +12 s; spread 9-12 yd (reference 2-4 yd from +6 s). The far ones
from +6 s: Starvation Effigy 245567 (stationary, casting 1238801, 40-55 yd, counted in the pack), Spirit of Hunger 245855
(39-55 yd, victim the tank, standing still for 10+ s, casting 1238760 at times), a Thornclaw Gatherer and casting Earthwhisper
Tenders. The tank moves in 1-3 of 9 parties per second. Not changed: the strafe-step compaction is open (Next).

# Round 2: the stand lane in the controller (stack point and compaction)

Base: rebased onto bots a8f2c7d4346 (i1903co landed; its eight duplicate commits dropped). Same staging, fresh suffixes,
nine +24 parties and one +2 copy per wave, staged one after another. Builds: run 10 = 5318dfd2be8 (lane written but reached
from `TankHoldsSpotLocked` only, which the stand calls in few ticks: effectively before, with the Fortifying Brew gate);
run 11 (dropped: the first lane build took rooted creatures for immobile ones); run 12 = 621fd63ed89 (lane from the
controller tick and the tank's melee posture; no step in the collapse's first 8 s); run 13 = eecc4d988ac, two waves in one
boot: wave 4 `aw-iw` + `jw` (+2), wave 5 `ax-ix` + `jx` (+2), staged 6 min apart, both on the final build. The stand_pack
fields are in `stand-pack-row.md`; readers `stand.py` (mplus-compare tank-position definitions), `kills.py`, `legsweep.py`,
i1903co's `route.py`. Outputs: `run10/`, `run12/`, `run13/` (`stand-wave4.txt`, `stand-wave5.txt`, `route-wave4.txt`,
`route-wave5.txt`, `legsweep.txt`, `kicks-gather1.txt`).

## First stand, +24 parties (before = run 10; after = run 13 waves 4 and 5)

| | reference | before | wave 4 | wave 5 |
|---|---|---|---|---|
| tank yd/s at the stand (median over parties of the per-sample median, +0..+30 s) | 2.14 | 0.00 | 0.35 | 0.56 |
| moving samples forward / strafe / back % | - / 51 / 44 | 17 / 37 / 41 | 29 / 46 / 28 | 22 / 40 / 30 |
| mean creatures behind (within 8 yd, over 90 deg off facing) | 2.6 | 0.3 | 1.0 | 1.2 |
| s to 90% of the pack within 8 yd | 8.8 | 12.9 (7/8) | 13.4 (7/8) | 10.2 (8/9) |
| share within 8 yd at +4 / +8 / +12 s | 0.73 / 0.83 / 1.0 | 0.59 / 0.71 / 0.89 | 0.61 / 0.88 / 0.94 | 0.50 / 0.76 / 0.94 |
| spread yd +0 / +4 / +8 / +12 s | - / 5.45 / 4.51 / ~2 | 9.2 / 6.2 / 4.1 / 2.8 | 7.3 / 7.6 / 3.4 / 1.5 | 8.5 / 6.9 / 3.3 / 1.9 |
| tank alive at stand +15 / +30 / +60 s | alive | 7/8, 6/8, 0/8 | 8/8, 8/8, 0/8 | 9/9, 8/9, 1/9 |
| members alive +15 / +30 / +60 s (mean) | 5 | 3.62 / 2.12 / 0.25 | 4.25 / 2.88 / 0.00 | 4.67 / 3.33 / 0.56 |
| tank health at the stand (median) | 68% | 86% | 71% | 89% |
| creatures killed by +15 / +30 s (median, `Group.pull.kill`) | pack dying +30..+40 | 0 / 1 | 0 / 1 | 0 / 2 |
| route pull 10 reached | - | 0/9 (run cut at ~12 min) | 7/9 | 4/9 (run cut at ~19 min) |

Round 1's wave 2 (run 5, `run5/route.txt`) for the route: route pull 10 5/10 at ~24 min, tank alive 9/10, 8/10, 1/10.

## Starvation Effigy, Spirit of Hunger, Earthwhisper Tender

- **Effigy** (`stand.py` Effigy table): two Effigies per party. The first is summoned at -15..-1 s, during the gather's walk,
  where the Spirit of Hunger is drawn (its spawn 11000504 at (4297, -5108), 55-75 yd from the stand): 3-57 yd from the tank at
  its summon and left at 40-60 yd as the tank walks back; it lives until it leaves the 60 yd scan, casting Insatiable Hunger
  on every player in 60 yd. The second is summoned at stand +10..+25 s 0.5-4.6 yd from the tank (the Spirit is on the tank
  by then) and dies 4-26 s later (median about 9 s; reference about 12 s from its appearance). The lane's stack point did not
  need to move for the second one (already on the tank); the first one is never in reach of the stand.
- **Insatiable Hunger 1238801** per party in `gather:1` (`run13/kicks-gather1.txt`): begun 7.18, completed 5.88, not
  completed 1.29 (reference 2 / 1 / 1); before 6.50 / 5.62 / 0.88. Not interruptible (SpellCategories 173275: DispelType 2, no
  PreventionType silence); the party's Purify Spirit dispels it. The excess is the first, far Effigy.
- **Spirit of Hunger 245855**: distance to the tank, median (max) at +2/+6/+10/+14 s: before 45.8 (57) / 18.1 (48) / 4.2 (31) /
  3.8 (5); wave 5 37.3 (60) / 16.9 (56) / 4.4 (32) / 4.3 (11). Reference 2-6 yd throughout. Its summon cast 1238760 is NOT
  interruptible in the client data (SpellInterrupts InterruptFlags 41, but SpellCategories 173264 has no PreventionType
  silence, so `SpellInfo::CanBeInterrupted` is false), and the reference interrupts none of the Spirit's casts (3 begun, 3
  completed, `mplus-compare kicks`). Its CreatureImmunities -172 (MechanicsMask 0x49967ef6) holds stun, fear, root,
  incapacitate etc. but not interrupt; the kick planner's hold (stun) orders already skip immune casters
  (`BotRotationMgrKick.cpp` `IsImmunedToSpell`), so no planner change. Its move speed when moving is 7.8 yd/s (run speed);
  it stands still under a chase generator (motion type 5), with the tank as victim and no generic cast, for seconds at a time
  during the gather's walk (`far` entries `0:tank:still:5`). Not found: the channel slot and `CanNotReachTarget` are not in
  the row yet (Next).
- **Earthwhisper Tender 241814**: interrupted share in the window 0.69 (before 0.62; reference 1.00 of 5 begun). Distance
  median 3.4-7.9 yd from +2 to +14 s, max 10-20 yd (reference 2.8-3.3 yd from +3 s). The lane walked toward a caster
  standing off 16 times in run 13 (`stack_caster`).

## Leg Sweep at the stand (`enemies_within(6) >= 10`)

`run13/legsweep.txt`: first Leg Sweep at stand +2.2..+8.9 s; incoming in the 3 s stun window against the 3 s before 0.63,
against the 3 s after 0.50 (n 19). Before (run 10): 0.41 / 0.23 (n 8). With the pack compacted earlier the cast lands later in
the stand's rise, so its window ratio to the seconds before is higher; it still halves the incoming against the seconds after.

## Still open

- The compaction steps are rare: of the run 13 stand rows in +0..+25 s, 29 `compact`, 118 `stack`, 1455 `loose`, 30
  `compact_none`. `loose` means the pack was loose and no step was taken in that tick; the likely blocker is
  `IsMovementPreventedByCasting` during the Brewmaster's Spinning Crane Kick channel (not confirmed: the row does not say which
  gate held). The tank's stand speed is 0.35-0.56 yd/s against 2.14.
- The first Starvation Effigy is summoned far from the stand during the gather's walk; the reference's Spirit of Hunger is hit
  3 s before the stand and summons 6.7 yd from the tank. The Spirit's gather leg order is the lever (the guide's gather), not
  the stand lane.
- The Spirit of Hunger's still periods under a chase.
