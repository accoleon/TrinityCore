# i1789c: the pre-pull edge spots test the encounter's bosses in 3D

Cause: `ClearOfUnengaged` (BotDungeonMgr.cpp) (1) dropped every creature more than 6 yd above or below the spot
(`BOT_DUNGEON_CLEAR_SPOT_HEIGHT`; The Twin Fangs stand about 24 yd under the platform) and (2) searched only 45 yd + margin
in 2D, but a boss's aggro radius adds its combat reach (the twins are scaled to about 28 yd), so a boss 50 yd away in 2D was
never found. Fix: an encounter boss (`IsEncounterBoss`: the countdown's boss and its partners) is tested at its 3D distance
against its attack distance + reach excess + margin, with no height filter and a search radius widened by 40 yd (its
combat reach is added to the 45 yd gate); every other creature keeps the 2D test, height filter and old radius.

| wave | stack | binary | Twin Fangs from the countdown | Nek'zali | first-20 s median TF / NZ | deaths TF / NZ |
|---|---|---|---|---|---|---|
| after-12 (i1789a) | i1789b | dae0ef4d30 | 8/10 (hb, hj engaged) | 9/10 | 98.1 M / 72.5 M | 4 / 0 |
| after-13a (3D test, no reach allowance) | i1789c | fc934041c1 | 9/10 (hn engaged) | 10/10 | 97.0 M / 70.9 M | 1 / 0 |
| after-14 (final) | i1789d, fresh | bd8ae8e9fa | 10/10 | 10/10 | 97.5 M / 70.5 M | 1 / 0 |

after-13a hn: the countdown started at 612611 ms, Vexhul engaged 2.7 s in (615323 ms) with Mellezelhn (ranged slot 0, spot
(652.2, 13.7), 49.5 yd from Vexhul in 2D) the first victim, Ithraz's victim Thaedrelxhn; the first fix still gated the boss at
45 yd + margin, so the spot read clear. after-14 has no engage before a countdown's end (every encounter has its `pull` row).
`pulls-after13.txt`, `pulls-after14.txt` are `pull_coord.py` over each slice's bots-events.sqlite (suffixes ha..hp);
`pull-coordination.check.out` is the check on after-14 (5/5). after-14 Twin Fangs first-20 s is 0.6 % under after-12's median
(range 92.6-106.0 M against 88.2-102.9 M); the one death (raid hp) is Submerge (1308556) by Ithraz, the mechanic of every death in after-12.
