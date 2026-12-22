# What kills the party at Den of Nalorakk's first gather, and nine corrections (item 1903, slice i1903ip)

Base slice/i1903im b8f53e89ca8 + slice/i1903ih's seven code commits. Second 0 = the collapse to the stand (else the stand), so i1903ih's medians read 104M / 291M here
against 99M / 287M in its own table. Reference: 26582959 (+24). Six parties are counts, not rates. `GatherLearn = 0`, `GatherMaxCreatures = 0`.

## Cause (i1903ih's final build, `step2-t*.txt`)

1. **The first Spirit of Hunger lives too long.** Reference: dead at +31, one Feast of Misery 1238687. Ours: two or three Feasts, about 25 s apart; 8-9M on the four others by +60
   against 2.2M. In ua, ub, uc and ue the first death comes 3 to 7 s after the third Feast, overlapping Razor Dive 1238439.
2. **Damage taken a second is not higher.** Four others to +20: 8.5M against 12.0M. Healer casts are alike; mana at 0/20/40/60 s 100/84/69/64 % against 100/88/74/68 %.
3. **Damage dealt is behind only before +20** (about 49M); +20 to +60 is equal (195M against 192M).
4. The Spirit takes 20.5M against 35.7M in the 30 s after it stands in the stack: it came late (ua, ub, uc: the draw stopped on the tank's health with the Spirit the only one left),
   the tank put 0-7 % of its single-target damage into it against 78 %, the dealers spent 5 to 10 of 30 s on other enemies.

## Wave a: six +24, cleared map, whole route gather (`wave-a.txt`, `yards.txt`, `wave-a*-victims.txt`, `draw-hits.txt`)

| | reference | i1903ih u | k: first seven corrections | n: all nine |
|---|---|---|---|---|
| damage to +20, median | 156M | 104M | 97M | 87M |
| damage to +60, median | 350M | 291M | 283M | 280M |
| first Spirit to +31, median | 40.3M | 16.4M | 13.3M | 16.5M |
| first Spirit first struck, a to f | -3 | 19 9 14 -7 5 0 | -4 10 -2 -4 1 0 | -6 2 2 -1 2 -3 |
| first Spirit dead | +31 | ua +118, ue +79 | ka +101, kc +114 | nd +81, nf +55 |
| wiped in the window | 0 | 5 of 6 | 5 of 6 | 4 of 6 |
| parties without a death | - | 0 | 0 | 2 (nd, nf) |
| members' yards 0 / +5 / +10 | 7 / 5.5 / 6 (i1903ih's reader) | 43.5 / 13 / 10 | 47 / 21 / 8 | 39 / 15 / 13 |

The Spirit is now struck by +2 in all six parties. **The medians of damage did not rise and the wipes are not solved.** nf is the intended picture: tank 25 s and dealers 20 s and more on
the Spirit, 140M to +20, no death.

## Wave b: ordinary map, the build's own gathers, until route pull 5 (`wave-b-p.txt`, `wave-b-q.txt`, `wave-b-gathers.txt`)

| | i1903ih r, +24 (six) | q, +24 (four) | p, +20 (four) |
|---|---|---|---|
| pull 5 dead | 6 of 6 | 4 of 4 | 4 of 4 |
| start to pull 5 dead, median | 173 s | 203 s (178 to 205) | 82 s |
| deaths up to then | 1 | 0 | 0 |
| creatures of the first gather | 9 | 9 | 14 |
| woken outside the plan, median | 2.5 | 3 | 1 |

+24 is slower than i1903ih's: three of four (qa, qc, qd) begin no second gather before pull 5, as ra and rf there. Past the window pa and pd (+20) wipe on the later gather of 13.

## Starvation Effigy 245567 sessile (`effigy.txt`)

It has one difficulty row (0), which all difficulties fall back to. Before: 17 of 160 steps between rows over 0.5 yd, up to 5.8 yd; after: 0 of 660. It engages and casts.
Cost: Insatiable Hunger 1238801 lands more often (12, then 20 and 29 in six parties): one that does not run into the stack dies later (median 7.4 s, then 9.0 and 8.7 s).

## `MemberWaitOf` (`member_wait`, one 60 s window of wave n while gathers ran)

45257 calls, mean 12 us, p99 128 us, max 163 us (211 in the next), 0.91 % of one core for six parties; twelve at once would be about 1.8 %, spread over their maps' threads.

## Checks

`offline-tests.txt` (749663 assertions, 748 cases), `final.check` 7 of 7, bot-state-teardown, bot-event-log-schema and `wow-sql-migration check` ok.

## Files

Wave a needs the switch and map SQL: branch `slice/i1903ip-wave-a` 873fb07dfae. `wave.sh`, `wave-b.sh`, `den-key24.stage`, `den-key20.stage`, `clear-map.sql`, `restore-map.sql`, `delete-*.stage`,
`readers/`, `RAW-WINDOWS.md`.
