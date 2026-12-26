# i1903vn-reach: who runs ahead of the healer, the party's shelter, the healer and the patrol

Den of Nalorakk +21, 14 whole keys in parallel on route `log-22980036` (`set.stage`, names pa to pn), one wave, played on commit `6ca997423ae1` (archive: `run.build`). The build before it was only booted:
its stage file was refused (a character name with three equal letters), and no key played on it.

**What the build holds**: `slice/i1903vj` 2d0417f62aa (storm, shelter, offerings), i1903ux's change 0c3ab3c8717, the gather led round a patrol's walk c19703a1c08 (no conflict; one call needed the new reach argument), and this set's changes.
The conflicts with i1903ux were one condition and two neighbouring comments: the storm side sent a damage dealer to the tank's shelter past creatures only when creatures the party passed lie behind it, i1903ux always when that shelter was
chosen for tank and healer. The second includes the first and was kept; `HoldsParty` of the storm side stays.

## Verdict: fail

| check | wanted | result |
|---|---|---|
| keys without a death | 12 of 14 | **8 of 14** - fail (i1903vj 6 of 14, p 0.71) |
| no wipe | 0 | **0** - pass (i1903vj 5 of 14, p 0.041) |
| timed | 14 of 14 | **14 of 14** - pass (i1903vj 9 of 14, p 0.041) |
| out of reach by the logs' measure, median a key | at most 90 s | **83.5 s** - pass (i1903vj 119.5, i1903ux 87.5, logs 103.5) |
| nobody more than 60 yd ahead of the healer on the ridge | 14 keys | **farthest 60 yd** (pf), median 40 - pass (i1903vj 5 keys over 60, median 51; logs 8 of 36 over 60, median 38) |
| no death more than 40 yd from the healer | 0 | **2** (pb 92 yd, pe 51 yd) - fail |
| median key time | at most i1903vj + 15 s | **1728 s** against 1752 (its 13 finished keys) - pass |

8 deaths in 6 keys, against 35 in 8. Deaths alone: the difference in keys without a death is not proved. The difference in wipes and timed keys is, against this control, but it belongs to the whole build: it
differs from i1903vj by i1903ux, the led gather and this set's changes together, and no set here separates them. Against i1903ux (1 wipe, 7 of 14 without a death) nothing is proved (p 1.0).

**Server stalls** (`tables/stall-vn.txt`, 54, 1.0 to 1.9 s): seconds 20-26, 673 (pl), 1029-1037, 1084-1090 and 1130, all 14 keys; no death within 6 s after one. 6 minutes had under 5000 world updates; pe 1050.2 and pa 1083.8 lie
in one of 481 updates. Without these two: 6 deaths in 5 keys, 9 of 14 without one. i1903vj without the deaths of its stalled seconds 530 to 630: 9 of 14 without a death.
i1903vj's stalls at 530-567 s fall into the time in which this slice was built (09:29:40 to 09:31:58 PST): the build may have caused them; not proved.

World update diff from the first key's first second (277 samples): median 10 ms, p95 105, max 644; `BOTPERF world_tick` max 1879 ms. i1903vj: 10 / 44 / 744, 2920. Host load reached 92. The summed time of the bot
functions is not higher than the control's (`ai_update` 1836 s against 2087), so the p95 is read as the host's, not the change's.

### The second control, i1903vu (`bots` abcfcaef2b5 with the led gather, without this set's changes)

14 keys: 2 without a death (p 0.046), 7 timed (p 0.006), 7 wipes (p 0.006), 58 deaths; 114 s out of reach by the logs' measure, 5 keys with a member over 60 yd ahead on the ridge (`tables/compare-vu.txt`, `*-vu.txt`).
**These p values prove nothing about the change**: i1903vu's parties had 284 stalls, all in seconds 115 to 222, the second gather; 11 of its keys have a death within 6 s after one. The same minutes of the clock are this wave's stalls at 1029 to 1090.
Without the deaths of seconds 100 to 260 it has 10 of 14 keys without a death, this wave 8 (p 1.0). What stands clear of the stalls is the ridge (5 keys against 0 over 60 yd).
The patrol joined there in 3 of 14 keys on `bots` with the led gather (xb, xf, xh; on the tank twice, on the Shaman once) and all three wiped, before or among stalls: the led gather alone does not keep it out.

## 1. The ridge before Sentinel of Winter

Logs (`tables/ridgelog.txt`, 36 runs, the 80 s before the boss): the damage dealers are 38 yd ahead of the healer at most in the median, 0 s beyond 40 yd in the median; nobody waits long out there. The tank is 27 yd ahead at most.
The party runs together; there is no separate wait to copy.

`WaitsToCloseUp` is no longer switched off by `BotBossFloorOrders::GatherPlace` (`BotHealerReach::MayWaitOnWayBack`). It cannot lock up: the puller waits for the members on the floor only once it stands with the pack, and from then on nobody
stops. In the wave 13 of 14 keys have the stop on the ridge (0 before), median farthest 51 to 40 yd, dealer seconds beyond 40 yd 4.5 to 0.5. The puller's wait for the floor did not grow on the whole (longest 8.1 s, pc; i1903vj 5.6).

## 2 and 3. Shelter (key uk of i1903ux, `tables/uk-shelter.txt`)

Cause of both: the seek's start is measured by the tank's walk alone. The tank stood where every shelter's way woke a creature, so nothing was measured and the seek began at the least lead, 6.0 s, for walks of 11 to 14 s. At the next storm the tank took the
healer's shelter (`via=healer`), but `SharedIndex` stayed -1, so the damage dealers refused it.

- `BotShelterPlan::MeasuresAll`: a tank that fights nothing and finds no shelter lets every member's walk set the start.
- `TankJoinsHealer`: with no shelter at all it goes with the healer up to 8 s into the wind instead of bearing 11 s of it alone.
- The healer's shelter the tank goes to becomes the party's (`SharedIndex`), and stays it while the tank stands there.

**The wave does not test this**: the tank picked `via=healer` in none of its 64 storms (`tables/shelters-vn.txt`). Unit cases only. Members in another shelter than the tank: 1 storm of 64 (pn: the tank left the others' shelter; nobody died), i1903vj 2 of 61.

## 4. The healer's deaths beside the patrol 11000565

The puller's waits are not the cause and are kept:

- i1903vj has no such waits (one, of 0.7 s) and the patrol joined there in 3 of 14 keys; all three wiped (je, ji, jm). ub, the only key of i1903ux the patrol joined, wiped too, after a wait of 0.1 s. **Every key of these two sets the patrol joined in the second gather wiped, 4 of 4** (i1903vu 3 of 3, among stalls).
- ua is another case: no patrol, last wait 32 s before, healer at full health at the stand. Razor Dive and Feast of Misery on it at once took 2.0 M in 6 s (`trace-ua.txt`). The same overlap is in keys without waits (ji 2.6 M; vc of i1903uz, jg and ue 2.1 each; ji and vc's sets have no such waits). That is defensives and Razor Dive, not the way.
- Logs (`tables/leadlog.txt`, 90 spans with tank and healer over 30 yd apart in the first 300 s): 7 s long in the median, the tank stands 1 s of it. The logged tank does not wait, so the wait is a precaution of ours, not their play.

**What brought the patrol in je and ji: the healer itself.** It stood back from the patrol, gave the wait up after 1.5 and 0.8 s and walked on into it (`way.round` `gave_up`; joined 1.1 and 2.3 s later). `PassesPatrol` took a few heavy strikes on
the tank for its fall: the members it went for had 44 to 100 % health in all six passes of the four sets (`tables/gaveup.txt`). Now a member must be below 50 % too (`PASS_HEALTH_PCT`). In the wave: no pass, and the patrol joined once
(pg 122 s, on the Warrior) without a death there. How much of that is the led gather and how much this rule is not separated.

## Deaths of the wave (`tables/deaths-vn.txt`; health over 6 s in thousands)

Forbearance on none. "Ready" is what the row lists as ready at the death.

| key, second | member | killer | health over 6 s | healer / tank yd | ready | what the rows show |
|---|---|---|---|---|---|---|
| pa 1083.8 | Arms | Sentinel of Winter, melee 1.00 M | full to 0 in one swing | 9 / 22 | Die by the Sword; Sacrifice, Lay on Hands | the boss's first target is the Warrior; the whole party stood on the floor 4 s, the tank was still walking in, 13 yd off |
| pb 103.3 | Subtlety | Razor Dive | 765, 763, 627, 448, 272, 86 | **92** / 99 | Feint; Sacrifice, Lay on Hands | on its way to a Warding Incense as the party left the other way |
| pb 226.6 | Elemental | Earthwhisper Tender, Earth Bolt x3 | 682, 704, 304, 699, 729, 731 | 29 / 30 | Sacrifice, Lay on Hands | 1.13 M in 6 s |
| pe 484.2 | Elemental | The Hoardmonger, Hearty Bellow | 833, 694, 461, 325, 186, 115 | **51** / 16 | Sacrifice, Lay on Hands | see below |
| pe 1050.2 | Holy | Sentinel of Winter, Raging Squall 0.87 M | 846 to 0 in one strike | - / 13 | Divine Shield | minute of 481 updates |
| pg 808.6 | Elemental | Glacial Tomb, Pulverize, wind | 399, 399, 835, 835, 293, 214 | 28 / 31 | Sacrifice, Lay on Hands | stood in one place for 10 s, up to 32 yd from the party, in the wind (Harsh Winds, Rumbling Ward) |
| pk 782.7 | Subtlety | Glacial Tomb | 174, 755, 529, 384, 143, 99 | 27 / 33 | Sacrifice | stood 14 s in one place, up to 27 yd from the party, in the wind (0.42 M of 1.06 M) |
| pm 186.5 | Elemental | Razor Dive, Feast of Misery | 540, 226, 100, 382, 209, 130 | 19 / 27 | nothing | 1.41 M in 6 s |

## Open

- **pe: a knockback parts healer and member and nobody closes up.** Hearty Bellow threw the healer and the Shaman apart to 67 yd at 479 s; both then stood and cast for 3 s, the Shaman at 58, 44, 31 %. A boss fight has no order for that.
- **pb: an errand for an offering goes on while the party leaves the other way**, 92 yd by the end.
- pa: how the Warrior becomes Sentinel of Winter's first target. Not looked into; whether standing on the boss's floor before the tank matters is not known. The members stood there early in i1903ux too.
- pg and pk: a member that stands still in Glacial Tomb and the wind, away from the pack. That it was held by the tomb, and whether anyone was sent to free it, is not proved.
- Over 100 s a key by our own measure (reach and sight, 103.5 in the median; i1903ux 94.5, i1903vj 130.5): boss fights 29 s a key, on the way to the stand 18, boon or gate use 13 (`tables/causes-vn.txt`).

## Checks

- Unit tests in a fresh work directory: `tables/tests.txt`. `wow-sql-migration check`: `tables/sql-check.txt`. `tidy gate`: `tables/tidy.txt`.
- No SQL and no `Bot.*` key changed. The boot's revision: `rev ok: i1903vn runs 6ca997423ae1 (its tree HEAD)`. `play.txt` prints the revision before that build, since it had begun to wait for the host; the archive's `run.build` is 6ca997423ae1.

`readers/`: every table's reader; raw files in `RAW-WINDOWS.md`.
