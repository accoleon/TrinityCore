# i1903cs: the Brewmaster's absorbs and self-heals at the +24 first stand (item 1903)

Reference: mplus-ref 26582959 (Warcraft Logs Rq8vjW6TXLaMwYPA#1, +24), tank Monksea (actor 1): crit rating 1154, versatility
1486, mastery 818, agility 2520 (combatantInfo). Staging: `docs/evidence/i1903co/den-key24.stage` / `den-key2.stage`, fresh
suffixes, no GM command. Before = i1903cq run 5 (`$RUNTIME_ROOT/evidence/i1903cq/bots-events-final.sqlite.zst`).

| set | run_id | build | parties |
|---|---|---|---|
| `wave1/` | 2 | 8dac85495cb: Celestial Fortune absorbs-taken = critical strike chance | ua-ui (+24), uj (+2) |
| probe | 3 | + brew shield debug line | va, vb (+24, read for the shield lines only) |
| `wave2/` | 4 | 3b7f919d14b: + Lustrous Gleam ends with Liquid Luster | wa-wi (+24), wj (+2) |

Wave 1 was cut ~12 min in by the probe's restart (after every first stand); `route.txt` route-pull counts are not comparable.

## Retail formulas (reference log) against ours

Readers: `refbrew.py` (reference per cast/tick), `refap.py` (reference attack power and auras at the stand), `ciap.py`,
`rdours.py`, `cfours.py`, `apstand.py` (ours), `mods.py` (DB2: every class-mask and label modifier of the four spells:
`db2-modifiers.txt`, none for any of them). SimulationCraft (midnight `sc_monk.cpp`, `absorb.cpp`) applies no multiplier of
its own to any of the four: spell data x (1 + versatility) only, Celestial Fortune `rng().roll(composite_melee_crit_chance())`
for 70% of the heal (Leech and percent heals excluded).

| source | retail (reference) | ours before | ours now |
|---|---|---|---|
| Celestial Infusion 1241059 | 68.04 AP x (1+vers) x (1+crit): shield / AP 117.4-124.3 (5 casts); Yu'lon's Grace 1.71% of max health against 1.0% spell value | 68.04 AP x (1+vers), no crit term; exhausted / AP 83.6 (debug 92-100 with ~48% vers) | `Brew shield` line: shield / AP median 120.3 (q 112.5-129.8, 30 shields), crit 39.3%; exhausted / AP 120.3 |
| Refreshing Drink 1265145 | 4.0 AP x (1+vers) per tick: 5.31-5.55 x AP, no crits | 5.16 x AP | 5.12 x AP (vers 22%) |
| Celestial Fortune 216521 | 70% of a heal at crit chance: 0.485 of non-Leech heals (by amount pairing), ability crit 0.43 | 0.357 | 0.342 (periodic ticks' Fortune lands at another ms: 1156 unpaired rows; total 14368/~41k = 0.35); crit 39% |
| Elixir of Determination 455179 | max(8% max health, 30% recently purified) (SimulationCraft) | parity | absorbs now x (1+crit) too |

The Celestial Infusion gap was the missing crit term: Celestial Fortune 216519 EFFECT_1 is SPELL_AURA_MOD_ABSORB_TAKEN_PCT with no
points. With it at the monk's critical strike chance, 68.04 x 1.24 x 1.43 = 120.6 x AP and 1.0% x 1.24 x 1.43 = 1.77% of max health
fit both reference shields. The probe on the wave 1 build read 135-143 x AP: our versatility at the stand was 46-58% (white rows
`vers_pct`), because Lustrous Gleam 1295147 (5 stacks) outlived Liquid Luster by 30 s; the reference drops both in the same ms
(`refap-26582959-20-50.txt` 27.3 s). Wave 2 (Gleam ends with the potion): vers at the stand 22%, shield / AP 120.3.

## First stand, `mplus-compare survival --ref 26582959 --window gather:1` (stand -3..+29 s, per second)

| term | reference | before (i1903cq run 5) | wave 1 | wave 2 |
|---|---|---|---|---|
| Celestial Infusion | 80.1k | 40.9k | 42.2k | 51.5k |
| Elixir of Determination | 40.2k | 38.9k | 16.0k | 52.5k |
| Celestial Fortune | 71.5k | 42.5k | 43.3k | 45.5k |
| Refreshing Drink | 25.8k | 9.9k | 7.9k | 11.3k |
| incoming after mitigation | 1.56M | - | 1.13M | 1.54M |
| healing received (effective) | 397.7k | - | 300.0k | 352.0k |
| effective health loss | 155.5k | 67.0k | 204.8k | 375.6k |
| tank alive +15/+30/+60 s (route.py) | - | 9/10, 8/10, 1/10 | 9/9, 9/9, 1/9 | 8/9, 4/9, 1/9 |

Celestial Infusion casts at the stand: 3.12 (wave 1) / 3.27 (wave 2) per 30 s; reference 3 (+1, +11.6, +24.4 s).

Wave 2's incoming after mitigation matches the reference (1.54M against 1.56M; wave 1 1.13M with the Gleam's extra
versatility), and survival falls with it: the stand survived on versatility the reference does not have.

## Still open (per source)

- **Celestial Infusion per second** (51.5k against 80.1k): the shield now matches per cast; the reference's shields are spent
  in ~4.5 s each (stack count 51 -> 16 in 32.5-36.5 s). Ours: compare the time to spend and the share expiring unspent.
- **Refreshing Drink** (11.3k against 25.8k): per tick at parity per attack power; the reference's attack power at the stand
  is 7.4-8.4k (Voracious Heart of Ula'tek 1297761 at 29.8 s: 4981 -> 5860; Light's Potential 1236616 potion at 33.3 s:
  6271 -> 7386; Devoured Strength 1305376), ours 5.4-5.6k (`wave2/ap-stand.txt`; ours drinks Liquid Luster before the gather,
  the reference Liquid Luster before and Light's Potential in the stand). Drinks consumed per stand: open.
- **Celestial Fortune** (45.5k against 71.5k): the proc rate follows the sheet crit (ours 39%, reference ~48%); the reference
  carries Devastating Power 1310414 (Twisted Horror's Tendril, crit rating, overlapping) at every Celestial Infusion; whether ours
  procs it is not read.
- **Elixir of Determination**: a trigger below 40% health; it moves with how low the tank goes (16.0k / 52.5k).
