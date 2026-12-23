# Dealers' damage against the +24 log (item 1903)

Code only: no party and no dummy ran on this build. Every "expected" is an estimate from the recorded keys (`RAW-WINDOWS.md`) and stored logs.
Proof here: the build and the boot (revision 059fb215cb8b, both changed SQL files in `updates`). No unit-tested file changed.
Readers run from `readers/` (`split.py` and `stance_boss.py` also read the event database): `load.py EVENTS.sqlite nb.pkl` first, then `X.py nb.pkl`.

## 1. Packs (`tables/fine-*`, `tables/strat-*`; ours weighed to the logs' creature counts)

| dealer | creatures | before k/s | logs / +24 reference | finding |
|---|---|---|---|---|
| Subtlety | 8-13 | 865 | 1034 / 1113 | corrected below |
| Subtlety | 5-7 | 575 | 577 / 644 | level with the logs' mean, below the reference |
| Arms | 8-13 | 860 | 859 / 858 | no gap at equal counts; our packs in the class 8+ are smaller |
| Elemental | 8-13 | 868 | 874 / 874 | the same |

At 14 and more Arms and Elemental are lower, on 24-28 windows of ours: open.

## 2. Subtlety's causes

| row | before | logs | cause | change | expected |
|---|---|---|---|---|---|
| Nimble Flurry 459497, k/s at 8-13 / 5-7 | 127 / 78 | 161 / 94 | the clone of Coup de Grace is not copied (`clone_flurry`: 0 of 152, logs 229 of 258; clone of Eviscerate 0 of 291 in the logs) | script | about 156 / 95 |
| Instant Poison 315585 from Nimble Flurry and 319190 | 29 / 32 % | 0 / 0 % | no filter on the source (`poison`) | aura script, world SQL | none from either; 3-5 k/s less |
| Goremaw's Bite 426591 inside Shadow Dance | 67 % | 11 % | Dance asks 30 energy, the Bite 55, so Dance came first (`dance`) | rotation | near the logs |
| Secret Technique within the Bite's 14 s | 63 % | 88 % | the same | rotation | near the logs |
| Shadow Blades with the Bite | 65 % | 100 % | the same | rotation | near the logs |
| Ancient Arts' clone on Secret Technique | 71-75 % | 95-99 % | Dance started before a finisher was readied | rotation | near the logs |

The order is worth roughly 30 k/s at 8 and more creatures. It holds Shadow Blades and Shadow Dance for a Bite up to 6 s away, and
that wait is not measured: idle time before a Bite is the number to watch.

Open: the clone of Coup de Grace hits 2.7 times its first strike, 3.5 in the logs (`clone_hit`, `coup_evis`); Flawless Form's stacks do not
explain it (`ff`), spell data and SimulationCraft show no such factor. Goremaw's bleed is critical in 9 % of the logs' ticks, never in ours.

## 3. Bosses (`tables/split.txt`, `tables/boss.txt`)

Party k/s in the +20 keys, gap to the +24 reference:

| boss | log | ours | carried creatures | silence | Heroism (ours alone) | rate while casting |
|---|---|---|---|---|---|---|
| The Hoardmonger | 1287 | 752 | 507 | 22 | -42 | 47 |
| Sentinel of Winter | 1438 | 796 | 615 | 63 | 0 | -36 |
| Nalorakk | 1239 | 622 | 490 | 78 | -11 | 60 |

1. Creatures carried into the boss: 490-615. The recorded keys ran with the carry off; the base commit has it.
2. Silence: nearly all Subtlety (6 / 44 / 51), long gaps after Eviscerate (`silent`). The base commit's early-match correction covers them.
3. Rate while casting: Subtlety 19-46 and Blood 20-34; Subtlety's is section 2, Blood's is not touched here.

In the +24 keys at The Hoardmonger death costs another 131 k/s, Elemental 75 of it.

Arms in Defensive Stance at bosses, 21.6 % of the time against 3.4 %: the earlier correction covers gathers only. 93 of the 96 stance
spans that ended there took 10 % of maximum health or more, on average 33-135 % by rule and boss (`stance_boss`; one span 379 %). Left as it is; it costs about 5-6 k/s.
