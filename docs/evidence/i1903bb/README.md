# i1903bb: +24 big pulls, ours vs the reference (Den of Nalorakk, Rq8vjW6TXLaMwYPA fight 1)

Readers (run from the repo root):
- `ref_fetch.py` fetches the reference windows; `ref_table.py` prints `ref-table.txt`.
- `ours_table.py <db> <run> <suffix>` prints the same readings for one staged party. The spirit1 window
  runs from the first hit on Spirit of Hunger 245855 to its kill (at most 60 s). The pull10 window runs
  from the first tank hit after chain 21 begins, for 46 s, cut at the wipe. Rows with target_entry 0 are
  excluded.
- The i1903ax/i1903az readers write `*-pulls.txt` (`an.py`: route pulls, deaths, wipes), `*-spirit.txt`
  (`spirit.py`) and `*-gather21.txt` (`gather21.py`).

The windows do not hold the same fight. The reference sweeps route pulls 1-8 together with the Spirit
(10-15 targets per AoE volley, tank melee taken 2349k/s unmitigated). Ours fights the Spirit with 1-3
creatures (tank melee taken 23-60k/s).

## Measurement (k/s; tank healing received excludes Stagger, which Warcraft Logs counts as healing)

| party | window | total | Brew | Feral | Resto | Arms | Outlaw | tank heal rx | deaths in window |
|---|---|---|---|---|---|---|---|---|---|
| reference | spirit1 (41 s) | 5448 | 650 | 1903 | 91 | 1375 | 1429 | 474 | 0 |
| reference | pull10 (46 s) | 3302 | 432 | 1317 | 62 | 783 | 708 | 442 | 0 |
| before run2 a | spirit1 | 868 | 199 | 225 | 20 | 137 | 287 | 153 | 4 |
| before run2 b | spirit1 | 139 | 66 | 24 | 22 | 17 | 10 | 150 | 4 (tank sight-pulling a Tender beside an Effigy) |
| before run2 c | spirit1 | 772 | 131 | 202 | 25 | 277 | 137 | 41 | 1 |
| before i1903az run6 i/l/m | pull10 | 256 / 464 / 378 | | | | | | 71 / 148 / 130 | wipe |
| after run5 j | spirit1 | 862 | 117 | 213 | 32 | 285 | 215 | 64 | 0 (Arms died later) |
| after run5 k | spirit1 | 904 | 108 | 250 | 49 | 293 | 204 | 40 | 0 |
| after run5 l | spirit1 | 816 | 131 | 236 | 44 | 179 | 226 | 47 | 1 |
| after run5 j | pull10 | 1212 | 168 | 295 | 54 | 347 | 348 | 90 | wipe 585 s |
| after run5 k | pull10 | 980 | 119 | 149 | 21 | 374 | 317 | 88 | wipe 641 s |
| after run5 l | pull10 | 787 | 175 | 91 | 3 | 195 | 323 | 154 | wipe 730 s |

Spirit of Hunger kill: before 70 s (i1903az), run3 d 148 s and f 63.9 s; after (lust) j 65.6 s, k 59.1 s.
The reference takes 28-34 s. Damage on the Spirit with lust: j 674k/s, k 726k/s; the reference does
~1.2M/s on the Spirit (Arms 375, Outlaw 334, Feral 318, Brew 153).

Tank, pull10. The reference's self-healing is ~370k/s: Vital Flame 77, Gai Plin 66, Celestial Fortune 56,
Elixir of Determination 41, Leech 32, Celestial Infusion 32, Gift of the Ox 27 and Refreshing Drink 14.
Ours is 47-55k/s: Vital Flame 13-21, Celestial Fortune 10-11, Gai Plin 6-9, Leech 5-8, Gift of the Ox 0-4,
Refreshing Drink 0. Absorbs: Celestial Infusion 11-13k/s, Elixir of Determination 4k/s.
Purifying Brew: ours 6.7-6.9/min over the run, the reference 10-13/min. Charges run out at the end of
pull 10. j's last purify is at 576.4 s; the pool then grows from 435k to 4.3M and the tank dies at 583.4 s.
Armor after the fix: 1798 (reference 1803). Dodge: ours 21/42 melee hits, the reference 91/185.
Creature melee per hit, ours `original` (Matriarch 680-866k, Spirit 1.06M), against the reference's
unmitigated (Matriarch 3.37M, Spirit 1.74M). The two fields may not measure the same point (ours may be
after armor), so this pair is unresolved.

Single-target per-hit damage on the Spirit (median, ours vs reference). The finishers are low: Between the
Eyes 100k vs 200k, Dispatch 58k vs 196k, Ferocious Bite 156k vs 239k, Ravage 120k vs 252k, Killing Spree
41k vs 81-104k, Blade Flurry 8k vs 35k, Tiger Palm 89k vs 186k. Mortal Strike, Slayer's Strike, Bladestorm
and Reap the Storm match or are higher. AoE targets per volley in pull10: 2-4 (the reference 10-15).

## Causes, ranked
1. Multi-target damage. Pull10 ours is 0.8-1.2M/s against 3.3M/s, from two things: the gather never
   stacks the pack (2-4 targets per volley against 10-15), and finisher per-hit damage is half the
   reference's. The tank's self-healing follows from this: Vital Flame heals from the monk's Fire/Nature
   damage, and Leech and Celestial Fortune follow damage and healing.
2. Tank sustain at the end of pull 10. When Purifying Brew charges run out, Stagger ticks reach 400k/s
   against a 1.24-1.46M health pool. Elixir of Determination gives 4k/s against 41k/s and Gift of the Ox
   0-4k/s against 27k/s. Neither is fixed here.
3. Fixed: item armor was TOTAL_VALUE, so Brewmaster's Balance +55% was not applied (1163 -> 1798).
4. Fixed: no Bloodlust on trash in keys (the Spirit is 44M, under the 80M boss gate).
5. Fixed: the tank sight-pulled kill-first Starvation Effigies (run2 b wipe).
6. Fixed: melee members held at the wait point in the chained gather did not attack.

Ruled out: AoE target caps or sqrt scaling (per-hit damage is in band, and the data are retail's), the
Stagger percentage (ours 0.8, reference 0.8-0.9), Elusive Brawler, and healer throughput in pull10
(ours 64-115k/s against 167k/s, the same order).
