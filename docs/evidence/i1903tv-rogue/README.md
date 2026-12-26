# The Subtlety Rogue's burst at the ridge and at The Hoardmonger, route `blood` at +21

Wave played on commit 9f752a1175c: 7 parties at the ridge (rtva to rtvg, called tva to tvg here), 7 one gather before The Hoardmonger (wva to wvg). Result: **fail**.
Older waves: tk (i1903tk, 14 ridge keys), tf (i1903tf, 5 Hoardmonger keys), sx (i1903sx, 12 whole keys). They ran on other base commits, so a difference to them is not the effect of this branch alone.
"The log" is 22980036; 15 stored logs at +20 and above have a Subtlety Rogue.

| check | wanted | this wave | before |
|---|---|---|---|
| Rogue, first 20 s at the ridge's stand, median | 0.75 of the log's 30.2 M | 6.1 M, 0.20 | tk 9.0 M, 0.30 |
| Rogue, first 10 s at The Hoardmonger, median | 0.65 of the log's 18.0 M | 6.1 M, 0.34 | tf 6.6 M, 0.36 |
| Shadow Blades, Shadow Dance and Secret Technique within 1.5 s of the log | 11 of 14 | 1 | 0 of 19 |
| Rogue's damage a second, ridge 0-90 s | not below | 0.23 M | tk 0.52 M |
| Rogue's damage a second, The Hoardmonger 0-40 s | not below | 0.55 M | tf 0.57 M, sx 0.38 M |

`tables/accept.txt`, `accept-before.txt`. The medians join two different things: in 8 of the 14 keys the pack the window is for was not there.

## Where the staged fight was the one to measure

**The Hoardmonger, 4 of 7 keys (wva, wvb, wvd, wve), pack with the boss** (`hoardmonger-full-pack.txt`, medians, against the 4 such keys of tf):

| | first 10 s | 20 s | 40 s |
|---|---|---|---|
| Rogue | 10.5 M (tf 5.2; the log 18.0; the 15 logs' median 12.8) | 18.8 (10.8) | 25.5 (21.1) |
| Arms Warrior | 4.6 (2.4) | 8.6 (4.1) | 16.3 (11.1) |
| party | 27.5 (21.8) | 49.9 (38.7) | 75.7 (71.0) |

**The ridge, 2 of 7 keys (tvb, tvd):** Shadow Dance 50 and 130 ms after it was due (tk: median 3.5 s for both spells), 9.4 and 8.5 creatures within 10 yd of her (tk median 3.9), 16.8 and 14.0 M in 20 s from the window's
opening (tk median 11.3) (`window14.txt`). Two keys are few.

**The other 8 keys:**
- wvc, wvf, wvg: a Spirit of Hunger 245855, spawn 11000565, joined the gather at second 61 to 66; the pack was fought down before the boss, who came with none to two of it (`hunger.txt`). It did so in 0 of 5 keys of tf. Why it joined is open.
- tva, tvc, tve, tvf, tvg: the pack the guide avoids was fought first and window 14 opened on its last 2 to 4 creatures, 57 to 156 s before the ridge gather (`window14.txt`, `course.txt`). In tk this was 3 of 14. Whether anything on this branch adds to it was not
  tested; the Rogue's finishers and damage a second in those fights equal tk's (0.22 to 0.38 M against 0.22 to 0.27).

## What made her late, and what it cost

1. **She stood behind the boss, away from the pack.** At The Hoardmonger's seconds 1 to 11 in tf 1.2 of 5.4 creatures were within 10 yd of her, 4.7 of the tank; in the logs 4.9 of 5.5. A place 60 degrees or more off his front reaches 4 to 6 (`geo.txt`,
   `readers/side.py`). Secret Technique, Black Powder and Shuriken Storm strike round the rogue. The largest cause. Corrected: `BotMeleeSpot::PackAngle`, `BotAI::TurnToPack`, for every melee damage dealer in a dungeon. In the wave she stood
   with 5 to 6 of 6 from second 3 or 4 on. Two of four then left the pack at second 6 to 7 (wvb, wvd: a kick, a guard order's target).
2. **Steps waited up to 4 s for Ancient Arts' finisher** with nothing stored to ready it (tf 4 of 5, tk 3 of 14). The logged rogues press no finisher in the 12 s before a stand or a boss (median 0) and arrive with a full bar and the finisher ready. Corrected: no finisher in the
   last 12 s (`burst_in_ms`, `stand_in_ms` in `261_subtlety.dsl`), Goremaw's Bite goes out when it readies the finisher itself, the wait is 2 s at most and 0.7 s when too few points are stored.
3. **She was 14 to 31 yd from the tank when the Glacial Tomb came** (tk 5 of 14: median 8.1 M in 20 s, 0.6 to 5.8 creatures within 10 yd of her). The walk to the tank before it used no gap closer, and Shadowstep was refused as
   `comes_to_stand`. Corrected: `BotAI::MusterLanding`, `BotPullChainRules::ChargeWaits`. In the wave: 3 Shadowsteps on that walk, none before.

## What is left

- **Shadowstep goes to a creature of the pack just before the boss is struck**, then the target changes to him 18 to 20 yd away: Goremaw's Bite `out_of_range` for 1.8 s in wvb and wvd.
- **Secret Technique 0.9 to 2.2 s after it is due, `not_ready`:** the global cooldown of Goremaw's Bite; in wve Coup de Grace went out in its place (`tv-casts.txt`).
- **The ridge's plan is another log's.** Windows 14 and 15 match log 26968381 (Shadow Dance 1.8, Secret Technique 1.9 s, Goremaw's Bite and Shadow Blades not in the first 25 s). Its Rogue deals 15.8 M in the first 20 s; ours dealt 14.0 and 16.8 from the window's opening. The logs that press all four within
  9 s of the stand deal 31 to 48 M (`steps-log.txt`, `shift.txt`), but for 0.75 of 30.2 M the guide's burst lines have to change.

## Blood Death Knight

Read, not changed. 6.1 M in 20 s against 12.5 in the log: Vampiric Strike 0.34 against 3.92 M, The Blood is Life 0 against 1.17, Death Strike 1.23 against 2.92 (`blood-spells.txt`). Vampiric Strike comes with Dancing Rune Weapon: the log presses it 1 s
after the stand, log 26968381 23 s after it. The plan has it in window 15, 22.8 s in, and it is kept until then (7 of 14 keys pressed it at 23 to 25 s) (`dancing-rune-weapon.txt`). The same choice of log as above; what it costs the tank's survival was not read.

## Deaths

No death in the 7 Hoardmonger keys. Two ridge parties wiped: the two that fought the whole gather with The Winter Squall. tk: 3 of 14. Whole rows with what stood ready: `deaths-ready.txt`.

| party | second, member, killer | ready |
|---|---|---|
| tvb | 279 Holy, 287 Arms, 290 Elemental, all The Winter Squall; 297 Subtlety, Glacial Revenant; 341 Blood, Avatar of Determination | nothing |
| tvd | 189 Elemental, Glacial Revenant, 62 yd from the tank; 220 Arms, Glacial Revenant, 108 yd from the tank | 189: Blessing of Sacrifice, Blessing of Protection, Lay on Hands, healer 60 yd away; 220: Blessing of Sacrifice, Lay on Hands, healer 93 yd away |
| tvd | 278 Holy, Terra Rumbler; 282 Holy, The Winter Squall; 286 Subtlety, Terra Rumbler; 315 Blood, Frigid Mauler | nothing |

Their causes were not traced.

World update diff during the keys, 188 samples of `server info`: median 1 ms, 95th percentile 21 ms, maximum 54 ms (`world-update.txt`: time, ms, host load).
