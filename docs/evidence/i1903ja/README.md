# Den of Nalorakk: every trash creature beside the stored retail runs

Base slice/i1903it 68a3572aeb9. Retail: the 54 stored runs of i1903ir (positions, health and debuffs in 24 of them). Ours before: party
runs 7 and 8. Values are medians (10th to 90th percentile) and n is the number of samples.
Full tables: `tables/before-*.txt`, `tables/retail-*.txt`, `tables/after-*.txt`; the readers are in `readers/`.

## Corrected

Share is the part of the damage our members took before armor in route trash and bosses at +24 (`before-share-24.txt`).

| share | creature: value | retail | before | after | cause |
|---|---|---|---|---|---|
| 11.8% | Territorial Matriarch: run speed | 8.0 yd/s | 7.0 | 8.0 set, not measured | `speed_run` 1; harder |
| 4.8% + 0.7% | Frostfang: run speed | 7.0 yd/s (n 1055) | 8.0 | 7.0 set, not measured | `speed_run` 1.14286; easier |
| 2.8% + 2.0% | Glacial Revenant: run speed | 7.0 yd/s (n 167) | 8.0 | 7.0 set, not measured | the same; easier |
| 4.5% | Earthwhisper Tender: swing to swing round an interrupted cast, less the cast time | 3.28 s (n 1591) | 1.61 s (n 1017) | 3.64 s (n 124) | an interrupted cast left the swing timer running; easier |
| | Earthwhisper Tender: swings a second of its fight | 0.236 | 0.283 | 0.243 (n 321) | the same |
| 4.3% | Frigid Mauler: swings a second | 0.365 | 0.391 | not reached | the same |
| 0.8% | Earth Bolt: start to start | 7.27 (n 2118) | 6.04 (n 2032) | 7.29 (n 143) | the cast was tried in the update the lockout ended; easier |
| heal | Healing Breeze: first, after the engage | 12.13 (n 352) | 23.07 (n 168) | 13.37 (n 11, wave 2) | Earth Bolt won every time both were due, first timer too late; harder |
| heal | Healing Breeze: start to start | 27.97 (n 393) | 33.71 (n 84) | 27.95 (n 26) | repeat; harder |
| | Lightning Bolt (Mystic): start to start | 7.27 (n 933) | 6.25 (n 167) | not reached | as Earth Bolt; easier |
| | Arc Lightning (Mystic): first, after the first damage | 8.84 (n 78) | 25.12 (n 18) | not reached | as Healing Breeze; harder |
| | Frigid Roar after a stun | 3.66 (n 17) | 26.21 (n 12) | not reached | a stopped cast ran the whole repeat; harder |
| 3.6% | Rumbling Ward: start to start | 18.22 (n 579) | 20.5 (n 90) | not reached | repeat; harder |
| | Shoot: start to start | 2.43 (n 5143) | 2.64 | not reached | repeat; harder |
| | Primal Echo / Poison Spear Volley: first, after the first damage | 4.75 (n 69) / 11.29 (n 67) | 6.54 / 13.48 (n 18) | not reached | first timer; harder |
| 0.2% | Starvation Effigy: swings | 0 in 1290 s, 203 creatures | 153 at +24 | 0 (56 creatures) | it swung; no-melee flag; easier |

### The cast checks (`SMARTCAST_CAST_CHECKS`, 0x1000, opt-in per row)

Retail starts of one creature lie 1.215 s apart or a multiple of it (`retail-grid.txt`: Tender n 2863, Beasttamer n 5985, Avatar n 507).
A kick leaves the repeat running from the start of the cast and the school locked, and the next cast waits for the next check.
A cast stopped by a stun has no cooldown: the creature starts it again as soon as it can. Rows due together are tried in id order.
The flag is on Tender, Mystic, Frigid Roar and Shoot only. Stored Venomous Abyss logs do not show the 1.215 s step (n 333).

### The swing timer (every map)

A finished cast already restarted the swing timer; a stopped one did not. Retail: gap less the cast time after an interrupt 3.20 s (10th
percentile 2.07, n 3478), ours 1.60 (0.75, n 1450). The Venomous Abyss: 3.65 (2.42, n 28), the same rule on another map.
Creatures and bosses only, not players or their pets.

## Left alone

| value | why |
|---|---|
| hit sizes, melee damage, health, swing interval, cast times, target counts | within 0.9 to 1.1 |
| first Razor Dive, Pulverize, Glacial Tomb, Effigy "after the engage" 1.20 to 1.32 | the engage is dated differently in a log; from the first damage they are 0.82 to 1.08 |
| Cryo Surge hits 1.77, Bellow 1.47 | how long members carry it (dispel, spreading), not the creature |
| Frostfang swings 1.11 | Bloodrush lasts 10 s on both sides; retail dispels it more often |
| Rotten Ground 0.36, Frostbite 0.74 | where the group stands; per landed swing Frostbite is 0.227 beside 0.215 |
| Earth Bolt and Lightning Bolt hits, 0.24 of them on the tank beside 0.54 and 0.47 | fewer hits land in retail because more are kicked; the tank's share is not traced |
| Poison Spear Volley: the Warbringer walks and swings while casting (n 142) | ours stands; 18 of our casts, small share; not corrected |
| retail swings 2.4 s apart, run speed 6.25 | slows of the players |

## The waves

Six +24 parties each, `../i1903ea/den-key24.stage` (`wave.sh`), `GatherLearn` 0, `GatherMaxCreatures` 10, ended after route pull 5.
Wave 1 set the first Healing Breeze at 3.5 to 10.5 s and it came at 7.3 s (n 11), too early; wave 2 has it at 5 to 15 s.
Per party (`tables/parties.txt`): the Tender's median start to start 6.07 to 7.29 s in both waves, pooled 6.08 and 7.28; party runs 7
and 8 pooled 5.58. Wave 2's party 3 was still fighting route pull 5 for the second time when the wave ended.
Neither wave reaches the second stretch, so Mystic, Mauler, Rumbler, Beasttamer, Warbringer, Frostfang and Revenant have no after value.
