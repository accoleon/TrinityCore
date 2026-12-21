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
