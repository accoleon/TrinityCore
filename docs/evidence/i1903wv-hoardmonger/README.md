# The Hoardmonger's slam: whom it goes at, and where the party stands before it

16 fresh parties of `i1903wd-pools/set2.stage` (+21, to second 620), build `b9a237865e3`, against the 28 plays of i1903vq (two sets). Archive: `RAW-WINDOWS.md`.

**Verdict: fail.** Two pool uses broke, and the wave did not play the corrected slam: he still faced the tank in 92 of 92 slams (section 2). The turn was corrected afterwards (`1d85448d377`) and seen in
one party only (`turn.stage`, `tables/turn-case.txt`): 5 slams, 4 at the healer, 1 at a damage dealer, none at the tank, nobody struck, no death in his fight. No wave has played it.

| check | wave | control | result |
|---|---|---|---|
| pool uses broken by the opened pack | 2 of 16 keys (fi, fn) | 6 of 28, p 0.69 | **fail** |
| his start, median | 270.7 s | 274.8 s, p 0.70 | pass |
| his kill, median | 496.5 s | 503.4 s, p 0.62 | pass |
| mushroom bursts (Putrid Burst) | 0 in 16 fights | 0 in 28 | pass |
| thrown by Hearty Bellow, median | 16.1 yd (290 throws) | 17.0 and 16.6 yd; logs 16.0 | pass |
| seconds until all are in the healer's reach, median | 0 (58 bellows; 4 of them 1.5 to 4.0 s) | 2.625 and 2.875 | pass |
| healers killed by Bonespike Slam 1235129 | 0 | 0 of 28 | not shown: he aimed at the tank |
| deaths in his fight | 0 of 16 | 2 of 28, p 0.53 | no difference shown |
| server stalls | one, 13:58:31, 832 ms, no death | | |

## 1. The slam in the logs

36 logs, 150 slams (`readers/slamlog.py`, `slamaim.py`, `slamaim2.py`). Cast 4.0 s, 12.7 s after the bellow, 120 degree cone of 50 yd (DB2). He has his direction 0.03 s into the cast and keeps it.
Of 63 slams with one player clearly in that direction: healer 26, damage dealers 37, tank 0. A random player other than his target. Struck in all: the tank twice, nobody else (healer 0 of 154, damage dealers 0 of 446).

## 2. Ours

- The two deaths of i1903wd: the healer stood 36 yd (ei) and 43 yd (en) from him as the cast began, too far to leave a 120 degree cone in 4 s. The two of i1903vj (jd, ji, 566.9 s): a server stall of about 2.1 s in the cast.
- Script: `CastSlam` picks a random player other than his target. Played, it changed nothing: 1235129 takes no unit target, `Spell::InitExplicitTargets` drops the one given, and he keeps facing the tank
  (`tables/slams.txt`). He is now turned to that player before the cast.
- Bots: order `near`: before a declared cone that may go at anyone, each member but the tank and those sent to a mushroom comes within about 18 yd of the slam spot. 358 orders in 92 slams.
  Healers beyond 25 yd at the begin: 2 of 92, in i1903wd 10 of 87, in the control 8 of 157. Nobody was struck; the control lost 3 hits in 157 slams, so this does not show a gain.

## 3. The broken pool uses

Both at pool 11000498, by Rotten Supplies 1297699 (`tables/pools.txt`, `readers/poolwhy.py`). fi: at 189.7 s the rule gave the trip and the channel 28.8 s, the pack was opened at 197.3 s, the use began only at 220.6 s.
fn: opened in the same second as the trip was ordered (192.4 s), use begun at 209.6 s. The trip of 140 yd took 31 s and 17 s.
Proposed cause, not proved: `BotGateOrders::PeaceLeftMs` divides the straight distance by `FootSpeed` of that moment (28.8 s less 18 s of channel is 13 yd/s); the real way ran at 4.5 and 8.2 yd/s. Not changed.

## 4. Deaths

None in his fight. Three healers died in the second gather, before him; none was in Forbearance (the last Divine Shield at 72 s in fh, at 80 s in fi, none in fq), and the tank stood within 11 yd.

| key, second | killer | health over the last 6 s (thousands) | own cooldowns |
|---|---|---|---|
| fh 153.7 | Keen-Eyed Striker, Razor Dive 1238439 | 675 to 151.4 s, 530, 182, 187, 0 | Divine Protection 498 used 147.9, Divine Shield 642 in 128 s |
| fi 156.9 | Spirit of Hunger, Feast of Misery 1238725 | 819 to 152.9 s, 424, 819, 426, 300, 403, 368, 0 | 498 in 12 s, 642 in 133 s |
| fq 147.5 | Keen-Eyed Striker, Razor Dive 1238439 | 385 to 143.6 s, 227, 213, 55, 241, 0 | **642 ready**, 498 in 12 s |

fq: the order for Divine Shield (143.1 s) was held by the global cooldown at 143.2 and 143.4 s and expired at 144.4 s; a second one, accepted at 146.6 s, had not fired at 147.5 s. Hits: `tables/deaths.txt`.

In the one party of `turn.stage`: Menvarga (Arms) at 148.2 s, Razor Dive 1238439, in the same gather, the healer 64 yd off; Blessing of Sacrifice 6940 and Lay on Hands ready, 6940 refused as out of range at 142.6 and 147.2 s.

## 5. Not proved

- That the party lives through the corrected slam over a full set: 5 slams of one party are all there is. He now goes at the healer or a damage dealer every time, at whom he did not go in any earlier set.
- That the `near` order prevents deaths, and the cause of the broken pool uses.
- The full unit tests ran on the state before the last script edits (`tests.log`, 1899 cases); the later commits change only `boss_the_hoardmonger.cpp`, which the tests do not link.
