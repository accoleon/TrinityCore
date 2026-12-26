# The healer with its tank: Den of Nalorakk, 12 parties of `blood` at +21 in one wave

Played on commit 4393e3930d64. Result against the check: **fail** (healer in reach 4 of 12). Commit 34bcd137f051 came after the wave: built, unit tested, **not played**.
`readers/owners.py DB [--trace]` ranks who held or led a member over 40 yd from its fighting tank; `readers/windows.py DB` is the check in the counted windows
(entrance to second 400; ridge to Sentinel of Winter's pull); `tables/*-i1903rw.txt` and `owners-i1903rh.txt` are the same readers over the earlier waves.

| check | i1903rw (10 `blood` parties) | this wave (12) | wanted |
|---|---|---|---|
| healer never over 40 yd from the fighting tank for more than 3 s | 4 | 4 | 11 |
| no first death over 40 yd from a living healer | 8 | 12 | 12 |
| no death in the window | 8 | 12 | 11 |
| seconds out of combat to second 400, mean | 69 | 55 | not above |
| seconds out of combat to Sentinel of Winter, mean | 207 | 236 | not above: **missed** |
| of it after the first ridge pull, mean | 14.8 | 16.0 | |
| each ridge pull within 1.25 times the log's | not measured | not measured | |

The ridge's added seconds lie before its first pull (mean 193 to 221 s; the slowest parties walk, stand and shelter longer). Why is not traced.
No random spread was measured: 8 to 12 of 12 without a death may be partly chance.

## What held the healer (before the change)
1. `owners.py` names `boon` and `chain:stays/stand`, but the walk's caller is `dungeon_gate_use`: `BotGateOrders::ShareErrands` gave the healer an errand 143 to
   164 yd ahead just before the tank began the next draw. In 3 of 5 entrance parties of i1903rw and 3 of 8 of i1903rh (`gate.errand` rows). It is the cause of the
   two stretches left untraced before: Morvikwa 228-242 s, Morvikwe 194-218 s.
2. The rim of Rotten Ground (Morvikwd 34-50 s): the follow-up patch of i1903rw.
3. Walks to a stand ahead of a tank still drawing; boss mechanics and casts while the tank runs.

## Rules, how often they acted
| rule | acted | effect |
|---|---|---|
| healer has no errand out of reach of its puller | no healer errand in the wave (7 before in two waves) | helped: no stretch of that cause is left |
| healer goes back to the puller before a stand ahead | 0 rows | nothing |
| target assist refuses a walk out of the party's reach | 3 rows, 2 parties | too few to judge |
| tank joins the healer's shelter | 0 rows | nothing |
| shared shelter with the fewest members apart | 60 choices, all with none apart | cannot be told from the choice before |
| follower leaves a short way in lasting ground | writes no row | not measurable; no stand of 8 s at a rim seen again |
| healer goes on through a patrol, tank waits longer for it | write no row of their own | not measured |
| members run back together | rows in one party, after its window | not judged |

## What is left over 40 yd
- Zudrelrcsh 162-187 s, Zudrelrcsl 166-189 s (85, 87 yd): traced. All five were ordered to shelter 4 before the pull; the four went, the tank walked on and drew,
  because `DrawPauses` answers nothing for a puller that fights nothing. It then took shelter 8 alone. Commit 34bcd137f051 has it go with the party.
- Zudrelrcsj 534-546 s (68 yd): the tank also walks past a shared shelter (12), but in combat. Cause open; 34bcd137f051 does not cover it.
- Morviksa and Morviksf 30-35 s: the tank runs about 10 yd/s, the healer casts and crosses Rotten Ground behind it. Morviksa 208-216, Morviksd 148-154 s: the healer
  follows 41 to 46 yd behind. Open; the wait for the trail belongs to i1903sb.
- Morviksb 370 s: knocked back 21 yd by The Hoardmonger (1235125). Morvikse 385 s: walks to a soak. Morviksd 390, Morvikse 360 s: at the same boss, not traced.

## Deaths
None in a counted window. After it, one party of twelve: Morviksc.

| second | member | killer | yards to the healer | ready (estimated from casts seen) |
|---|---|---|---|---|
| 428.9 | Elemental | The Hoardmonger 1235129 | 50 | Blessing of Sacrifice |
| 738.6 to 746.6 | Blood (nine lethal rows, last Territorial Matriarch melee) | ridge gather | 10 to 13 | Blessing of Sacrifice, Blessing of Protection, Anti-Magic Shell |
| 748.2 | Elemental | Frostfang melee | 9 | Blessing of Sacrifice, Blessing of Protection |
| 750.4 | Holy | Frostfang 1265400 | - | none known |
| 750.5 | Arms | Territorial Matriarch melee | 7 | Blessing of Sacrifice, Blessing of Protection, Die by the Sword |
| 803.1 | Blood | Frostfang 1265400 | 7 | Blessing of Sacrifice, Blessing of Protection |
| 803.5 | Holy | Avatar of Determination melee | - | none known |
| 816.5 | Subtlety | Terra Rumbler 1296519 | 342 | Blessing of Sacrifice, Blessing of Protection |
