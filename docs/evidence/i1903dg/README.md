# i1903dg: Brewmaster damage against the reference Brewmaster (Rq8vjW6TXLaMwYPA#1, mplus-ref 26582959) (item 1903)

Readers: `ability7.py ROOT REF OURS[:RUN] SPEC [MIN] [--party ..]` (mplus-compare audit's per-ability table cut to the
1-s bins with >= MIN targets), `mech.py` (per proc: bursts, hits per burst, triggers per burst), `shrapnel_check.py`
(Fiery Shrapnel secondary/primary per burst against the script's rule), `stand_survival.py` (deaths, wipes, Brewmaster
casts in the first N s of each key), `spirit_ttd.py` (Spirit of Hunger time to die).

## Mechanics checked (baseline i1903dc wave 3: `baseline-dc-w3-mech*.tsv`)

| proc | trigger, targets | verdict |
|---|---|---|
| Harmonic Surge 1271011 | Tiger Palm spends Potential Energy; ref 0.95 surges per Tiger Palm, ours 0.50 (half our Tiger Palms were fillers with no charge), 7+ targets 0.82 vs 0.97; secondary sqrt(5/N) matches ref per-hit | script right; the gap was Keg Smash rate (1 charge per Keg Smash) and target count |
| Aflame 1301418 | In Flames patch per ignited Keg Smash, 1 s pulses; Aflame hits per Fiery Shrapnel hit ref 5.6, ours 4.85 | script right; gap = Fiery Shrapnel count (Keg Smash rate) and targets |
| Overwhelming Force 452333 | one burst per Tiger Palm / Blackout Kick both sides; 7+ hits/burst 7.1 vs 9.6 | script right; gap = pack size |
| Special Delivery 196733 | bursts per brew 0.86 vs 0.93; 7+ targets ratio 0.99 | right |
| Coalescence 1292919 | with Aspect of Harmony 450763 the sum is 44.3k/s both sides at 7+ | right (split differs) |
| Bring Me Another 1265138 | "Gaining an Empty Barrel resets the cooldown of Keg Smash": not implemented (no reference in the core) | **fixed** |
| Fiery Shrapnel 1301619 | "reduced damage to additional targets": ours full damage on every target (per hit 2.2x ref) | **fixed** (0.42 x sqrt(5/N) fitted to ref non-crit hits) |

The reference's Keg Smash runs every 4.0-5.7 s (11.4 cpm) because each Empty Barrel gives a charge back; ours was
charge-bound at 9.5 cpm.

Offline check of the fixes (final waves): `final-keg-restore-count.txt` (1768 Empty Barrel gains: 318 restored 0->1,
766 1->2, 684 at full charges, never a gain that did not restore below the cap); `final-shrapnel-check.txt` (412 bursts,
measured/expected secondary share median 1.000).

## Rotation (damage rows of 268_brewmaster.dsl)
- Spinning Crane Kick no longer replaces Tiger Palm at 8+ enemies once Keg Smash is known (ref 0 at 7+ targets, ours 6.7 cpm).
- Breath of Fire above Keg Smash (SimulationCraft master_of_harmony order); with charges restored, Keg Smash above it
  cast KS-KS and Breath of Fire fell to 6.5 cpm.
- Keg Smash yields to the Celestial Infusion filler row: the intermediate build (ka-ki) starved it (353 -> 209 casts over 9 parties).
- Chi Burst unchanged (on cooldown); a pack gate tried in the first wave cut its casts without more hits per cast.

## Results (first 270 s of each key, the reference's span to its first boss; `audit-0-270-*.txt`)

| | baseline dc w3 (va-vi, 9) | intermediate ka-ki (9) | final na-ni + pa-pi (18) | reference |
|---|---|---|---|---|
| Brewmaster dmg per in-combat s | 246.4k (0.60) | 271.9k (0.67) | 257.8k (0.63) | 407.8k |
| at 7+ targets | 419.7k (0.82) | 508.0k (0.99) | 448.4k (0.88) | 510.7k |
| targets per s | 3.21 | 3.56 | 3.43 | 9.71 |
| deaths / party, tank deaths, wipes | 0.22, 0, 0 | 1.44, 2, 2 | 2.39, 5, 7 | |
| Keg Smash / Breath of Fire / Tiger Palm / Celestial Infusion per party | 37.7 / 30.8 / 70.0 / 12.4 | 59.7 / 46.7 / 38.7 / 8.4 | 56.6 / 41.8 / 38.1 / 12.4 | |

Earlier i1903dc waves on other builds, same window: run 2 2.56 deaths/party (4 wipes), run 3 1.56 (2 wipes). Damage
taken by role in the window is unchanged (tank 69.3M vs 65.2M per party, dps 25.6M vs 23.4M); healing done by the healer
is ~15% lower; Spirit of Hunger time to die unchanged (72.2 vs 70.4 s median).

Per-ability at 7+ targets: `baseline-dc-w3-ability-7plus.tsv`, `final-ability-7plus.tsv`.
