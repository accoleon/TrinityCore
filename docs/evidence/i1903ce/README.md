# i1903ce: Restoration healing at the +24 first stand (item 1903)

Base: slice/i1903cb 7e1b37da34c. Staging: i1903cb's `den-key24.stage` / `den-key2.stage` as is, fresh suffixes, no GM command.
Reference: Warcraft Logs Rq8vjW6TXLaMwYPA#1, stand at fight 31.0 s (`ref_healer.py [STAND_S] [SPAN_S] [--timeline]`).

| wave | run_id | build | +24 | +2 |
|---|---|---|---|---|
| 1 | 4 | 6cd2eff76a9 (stream totems and Healing Rain at the shaman's casting speed, read every tick; Tidewaters on the set rain; Surging Totem 5 s into a stand) | ka-kh (kc, kh no stand) | ki |
| 2 | 5 | + 04c40015226 (keystone stand rows: Surging Totem as the tank stops, heals on health now, tank only at 70%; gather Riptide on the tank) | la-lh (la, lf no stand) | li |
| 3 | 6 | + projected-band rows held while `stand_ms` > 0 | ma-mh (mf no stand) | mi |
| 4 | 7 | + those rows held while `keystone_running` (`stand_ms` reads 0 part way into the stand) | na-nh (nf, ng no stand) | ni |

Readers: `stand_heal.py DB RUN 32 SUFFIX...` (rain pulses and targets, totem volley intervals, Tidewaters, casts per minute
alive), `heal_targets.py DB RUN SUFFIX...` (direct heals by target, projected picks on the tank at 90%+, healer self-heal),
i1903cb's `healer_spells.py` (healer by spell), i1903bx's `stand_check.py` (tank survival, wipes, route pull 10),
`audit/` = `docs/evidence/i1903-audit24/audit24.py` per wave. i1903cb wave 3 baseline numbers come from its archive
(`$RUNTIME_ROOT/evidence/i1903cb/bots-events-final.sqlite.zst`, run 6). Tables in `tables/`.

## Results (32 s from the first stand, pooled over the parties that stood)

| | ref | cb w3 | ce w1 | ce w2 | ce w3 | ce w4 |
|---|---|---|---|---|---|---|
| healer effective k/s | 301 (direct heals, no absorbs) | 198 | 220 | 188 | 254 | 215 |
| Stormstream Totem volley interval s | 1.53 / 1.13 under Bloodlust | 1.74 | 1.12-1.15 | 1.13 | 1.13 | 1.12 |
| Stormstream M / Healing Stream M | 1.24 / 0.96 | 0.42 / 0.40 | 0.98 / 0.55 | 0.91 / 0.67 | 0.72 / 0.72 | 0.89 / 0.71 |
| Healing Rain M (heals) | 1.40 (181) | 0.35 (55) | 0.39 (60) | 0.38 (67) | 0.65 (105) | 0.37 (61) |
| rain targets per pulse | 6 | 3.24 | 2.88 | 2.79 | 3.33 | 2.97 |
| Tidewaters M | 0.21 | ~0 | 0.16 | 0.14 | 0.24 | 0.27 |
| Surging Totem after the stand s | 7.5 | 7.7-20.6, gb none | 6.4-13.2 | 0.8-5.8 | 0.2-4.2 | 0.3-3.8 |
| direct heals on tank / dps / self | 7 tank in 30 s | 53 / 17 / 8 | 50 / 19 / 6 | 43 / 17 / 5 | 59 / 33 / 5 | 13 / 42 / 11 |
| tank picks at 90%+ health | - | 24 | 29 | 22 | 33 | 0 |
| healer self-heal k/s | 221 | 66 | 35 | 56 | 49 | 46 |
| mana spent per party | ~51k | 34k | 84k | 36k | 58k | 68k |
| tank deaths after stand s | alive | 0-44 | 16-63 | 17-67 | 26-62 | 31-74 |
| audit24 party ratio (/cs) | 1 | 0.42 | 0.42 | 0.51 | 0.51 | 0.50 |

The +24 tank dies at every stand in every wave; no +24 party reaches route pull 10; the +2 copies hold (ki, li, ni alive,
mi tank dies at 107.7 s).
