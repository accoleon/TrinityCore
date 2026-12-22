# i1903jq: why our dealers strike half as many enemies as the reference

Den of Nalorakk, reference `mplus-ref` 26582959 (+24, `Rq8vjW6TXLaMwYPA#1`) against party runs 9 and 10 (six +20 and six +24 parties each), then four waves
of six +20 and six +24 parties from the key's start to The Hoardmonger's pull. `GatherMaxCreatures = 10`, `GatherLearn = 0`.
Readers in `readers/`, their tables in `out/`; raw archive in `RAW-WINDOWS.md`. `readers/live.sh` reads the slice's database in place.

## The terms (`stake.py`, `out/stake-p9.txt`, `out/stake-p10.txt`, whole run)

Our seconds priced at the reference's damage by struck count, so only the count counts; put right in the order (c), (b), (d), (a). Party k/s; the reference has 2944.

| | run 9 +20 | run 9 +24 | run 10 +20 | run 10 +24 |
|---|---|---|---|---|
| ours | 1244 | 1189 | 1244 | 1070 |
| (c) a dealer strikes nothing | 0% of the gap | 0% | 0% | 0% |
| (b) share of the living struck | 1% | 1% | 2% | 1% |
| (d) one to three alive | 647, 38% | 617, 35% | 628, 37% | 680, 36% |
| (a) how many are alive otherwise | 1024, 60% | 1114, 63% | 1026, 60% | 1172, 63% |

- (c) A dealer strikes nothing in 4 to 8% of the seconds, the reference's in 6 to 8.5%. Time out of reach is no gap to the reference.
- (b) Ours strike 0.93 to 1.03 of the living, the reference 0.93 to 1.00. The pack's compaction is no gap either.
- (d) One to three are alive in 50 to 63% of our seconds, in 9 to 12% of the reference's: 650 to 1007 s a party.
- (a) Alive on average: ours 3.5 to 4.6, the reference 10.3 before the boss and 9.3 after it. It opens route pulls 1 to 8 within 8 s and holds 12.5 alive over the
  next 93 s; ours held 2.7 to 3.3 there (`out/route.txt`).

## Ground and wind

`ground.py`, `stand.py` (`out/ground-*.txt`, `out/stand.txt`), run 10, a party, three dealers. The next strike follows a clear by 0.1 to 0.2 s in the median: members come back at once.

| ground | escapes +20 / +24 | s out of it | first spot in reach | damage not dealt, M | damage standing would have cost, M |
|---|---|---|---|---|---|
| Rotten Ground | 268 / 338 | 83 / 120 | 0.84 to 0.86 | 30 / 39 | 23 / 31 (a dealer has about 1.1) |
| Poison Spear Volley | 78 / - | 57 / - | 0.32 | 10 / - | one hit of about 1.0 each |
| Pulverize | 16 / 22 | 62 / 84 | 0.13 to 0.18 | 4 / 8 | one hit of about 1.0 each (5 hits seen) |
| Snowdrift | 10 / 19 | 8 / 11 | 0.76 | 2 / 6 | no hit seen |

Escapes cost 4% of the party's damage and save its lives; no correction. Harsh Winds (`wind.py`, `out/wind-*.txt`): our dealers strike 2.7 to 3.3 of 3.5 to 4.3 alive during
it and nothing in 5 to 12% of the seconds; the reference 9.3 of 9.3 to 10.0, never nothing, 2 to 4 yd from the tank. The wind hit the reference once (660 s, four
members); the cache holds no Sheltered aura, so when it goes in and out is not known. The count alive is the difference there too.

## Corrections, one commit each

1. The next pull is looked for past the route pulls the party already fights. The search ended at the pull being fought: 247 to 303 s a party.
2. A creature of the pack nobody has drawn keeps the next pull from no fight: 60 to 130 s a party.
3. `OverlapPullYards` 80 -> 120.
4. A pull beside a fight takes no gather the projection refuses (it was taken as forced).
5. The puller's pick uses the search of 1: the chosen pull was not among its candidates, 23 times in wave 1.
6. The puller takes no combat reference to a pull it has not reached: the pull counted as joined and the tank stayed (15 of 70 joinings of wave 1, 33 of 84 of run 10).
7. One pack brought to a fight is drawn as a gather: first creature engaged after 1.2 to 3.0 s instead of 14 to 18 s in the median (`out/phases-*.txt`).
8. A pull is brought to a fight only below a 20% projected chance of a death, counting the whole route pull and every living creature. Over waves 1 to 3
   (`out/chance.txt`) overlaps below 20% ended in a wipe in 4 of 119, at 20% and more in 15 of 56; a wipe costs 61 s to the next fight.

## The waves (`out/wave.txt`, to The Hoardmonger's pull, median of six; deaths and wipes summed over six)

| | struck a dealer | alive | s with 1-3 alive | dealer s striking nothing | party M/s in combat | s to the boss | deaths | wipes |
|---|---|---|---|---|---|---|---|---|
| run 9 +20 | 3.50 | 3.69 | 216 | 97 | 1.61 | 591 | 2 | 0 |
| run 10 +20 | 3.66 | 4.09 | 206 | 102 | 1.64 | 633 | 5 | 1 |
| wave 1 +20 (1, 2) | 4.93 | 5.73 | 182 | 90 | 1.67 | 643 | 11 | 2 |
| wave 2 +20 (1 to 6) | 4.74 | 5.47 | 168 | 122 | 1.78 | 563 | 1 | 0 |
| wave 3 +20 (1 to 7) | 5.40 | 6.63 | 119 | 166 | 1.64 | 656 | 28 | 4 |
| **wave 4 +20 (all)** | **5.08** | **6.11** | **118** | **134** | **1.82** | **583** | **7** | **0** |
| run 9 +24 | 3.60 | 3.96 | 348 | 120 | 1.71 | 909 | 23 | 2 |
| run 10 +24 | 3.27 | 3.36 | 436 | 110 | 1.59 | 938 | 18 | 2 |
| wave 1 +24 | 4.23 | 4.74 | 301 | 133 | 1.80 | 969 | 39 | 5 |
| wave 2 +24 | 4.33 | 4.62 | 273 | 84 | 1.78 | 3 of 6 there | 18 | 3 |
| wave 3 +24 | 4.44 | 5.38 | 176 | 192 | 1.67 | 1 of 6 there | 47 | 5 |
| **wave 4 +24** | **4.33** | **4.86** | **230** | **150** | **1.74** | **4 of 6 there: 747, 761, 772, 998** | **36** | **4** |

Waves 2 to 4 were ended before every +24 party had pulled the boss. At +24 the count and the low seconds are better than in runs 9 and 10; the damage a second is not
beyond their spread (1.59, 1.71) and more members die (36 against 23 and 18). The three wave 4 parties without a wipe came to the boss after 747 to 772 s.

To the boss, the terms in wave 4 against runs 9 and 10 (`out/stake-to-the-boss.txt`, share of the gap): (d) 21% and 16% against 17 to 21%, (a) 63% and 75% against 73 to 79%, (b) 16% and
7% against 3 to 6%: while the tank draws the next pull the dealers strike the old one only. Priced this way ours rose from 1122 to 1182 to 1627 (+20) and 1356 (+24).

## What remains

- The +24 wipes: Spirit of Hunger 1238725 with Keen-Eyed Striker Razor Dive 1238439 lead the damage in nearly all of them (`out/wipes-w*.txt`). In wave 4, read 19 minutes in, three of 29 overlaps
  projected below 15% ended in one, so the projection holds these two too low.
- Our party deals less than the reference with ten and more alive (2.5 to 2.9 M/s against 3.2 to 5.4, `out/damage-by-count.txt`), and more than it with up to seven.
- The Spirit of Hunger 11000593 stands 4 yd from the Salmon Pool the gate lane picks and is no route pull; the reference leaves it alive. Every party fights it alone, 42 to 66 s.
  The pull that a gate trip is about to wake could come to the last fight; `NextBeside` answers `none_left` there (47 and 64 s a party in wave 4, `out/low-w4.txt`).
