# Whole keys of the last gather version: eight of route 22980036 at +21, six of 23351536 at +20

One build (`slice/i1903uy` 950e6fe1b59: `bots` 5d63aa8d9c9 and the code of i1903uk and i1903up), one wave of 14 keys at once (`set.stage`, names va-vh and wa-wf,
`mplus-run play --no-give-up`, `AllowTwoSide.Interaction.Group = 1`). No change of code, SQL, rotations or guide. Keys began 08:30:47-56 PST; every party's first plan was at 7 s and first blow at 11-15 s.

## Result: fail (deaths, and one key not finished)

| check | wanted | measured | | without wd and wf (stall) |
|---|---|---|---|---|
| eight whole keys of 22980036 timed | 8 of 8 | 8 of 8 (1617-1792 s, median 1696; i1903uq 1692) | pass | same |
| the same without a death | 0 deaths | 3 deaths (va, vd, vg) | **fail** | same |
| second gather of 23351536, median | <= 155 s | 115.5 s (107-144) | pass | 110 s |
| patrol 11000565 joins | <= 1 of 14 | 1 (wc) | pass | 1 of 12 |
| wipes | 0 | 0 | pass | 0 |

The six +20 keys are not part of the death check: 5 of 6 timed (1729-1811 s), 2 deaths (wa, wf), **wb not finished** (at Nalorakk, 41 s into the fight, when the watch ended).

Server stalls (`tables/stall.txt`, per2's rule): two party gaps of 1000 ms, exactly the threshold, both at second 1584 (wd, wf). No death within 6 s after one.

## Questions

1. **Gathers.** Second gather of 23351536 by the report's place seconds: 115.5 s, against i1903tz 150, i1903uk 196, i1903up 164. By the creatures (begin to last one dead, `tables/gathers*.txt`): 110 s, against tz 96 and uk 116. The two measures differ, so
   "faster" holds for the place (which includes the way to the next pull) and not for the gather's own fight beside tz. The last creature is in 33 s after the begin (tz 35, uk 32).
   **The tank keeps off the patrol's walk** on the way from the Keen-Eyed Strikers to the stand (`tables/lead*.txt`): 2 to 20 yd least, median 16; 22980036 8-20, 23351536 2-19. i1903uq 0-4, i1903uk 0-4, i1903tz 0-17.
   **The patrol still joins once**: wc 152.4 s, `creature_woken` = notice, the mage's Mirror Image at 16.2 of 16.5 yd, 4 s, evaded.
2. **First gather**: no death in any of the 14 (deaths to second 420: 3 of 14 keys - wa 142 s in the second gather, wf 230 s in the third, vg 402 s at The Hoardmonger; i1903tz 0, uk 3, up 4).
3. **Route 22980036**: all eight timed, three deaths, no wipe. The acceptance does not hold on it (deaths).

| gather, median s after its begin (drawn / collapsed / cleared), keys with a death | this wave | i1903uq | i1903tz | i1903uk |
|---|---|---|---|---|
| 22980036 first | 32 / 33 / 104, 0 | 32 / 32 / 92, 0 | | |
| 22980036 second | 31 / 35 / 96, 0 | 33 / 34 / 101, 1 | | |
| 22980036 third | 16 / 32 / 101, 0 | 19 / 32 / 103, 0 | | |
| 23351536 first | 31 / 28 / 90, 0 | | 29 / 28 / 97, 0 | 30 / 27 / 79, 0 |
| 23351536 second | 33 / 34 / 110, 1 | | 35 / 37 / 96, 0 | 32 / 34 / 116, 2 |
| 23351536 third | 17 / 40 / 121, 1 | | cut at 420 | cut at 420 |

"drawn" is the last creature of the pack entering combat (up to 5 s past the collapse, so it can read later than the collapse).

Seconds beside log 22980036 by place (`tables/sections.txt`, medians / worst; i1903uq): stairs and causeway +99 / +111 (+94 / +104), ridge +42 / +128 (+28 / +100), Sentinel of Winter +22 / +54 (+22 / +39), The Hoardmonger +20 / +28 (+20 / +40),
Nalorakk +19 / +35, second gather +16 / +50 (+20 / +38), Loa Speaker Nanea +10 / +21, snow field -12 / +52 (+22 / +41), walk to the stairs -30, first gather -14. Sum of the medians +174 (+188).

Boss seconds of each key are in `tables/keys.txt`, forces too (756-794 of 729).

## The new rows (`tables/rules.txt`)

| row | count | what followed |
|---|---|---|
| `patrol_walk` takes | 149, all 14 keys | 2 rows followed by a patrol join; 10 with a death within 120 s; in 24 rows (va, vb, vh, wb, wc) a member was over 60 yd from the tank in the next 40 s (to 87 yd) |
| `patrol_walk` too_long | 17, 10 keys | no join after |
| `patrol_walk` none | 11, 11 keys | 1 followed by a join |
| `off_walk_first` | 12 (6 a route) | |
| `walked_off` | 5, all goes, none waits | each creature drawn 0.5-0.8 s after |
| `chain` defer / skip | 3 / 5 (22980036) | |

Rows repeat while one leg is planned, so the counts are rows, not decisions.

## What looks wrong

- **wb, ridge, about 450 s lost, key not finished** (`tables/melee-gate.txt`, `tables/report.md` gathers: `gather_stand` 506 s). From about 940 to 1389 s the Terra Rumbler 241911 stood at (4547, -5253) with the tank on it, and the Arms Warrior and the Rogue
  stood 36 yd off at (4573, -5228): `pull.melee_gate` `walk_path` `stand` (their walk to it passes inside Sentinel of Winter 244100's notice, margin -1 yd), 1743 rows in wb, at most 143 in any other key (i1903uq at most 32). Healer and mage were 13 yd from it.
  Most damage on it was absorbed, so three members did not kill it for about 450 s. The Sentinel was begun at 1409 s (others about 1000). Whether this build's way rules placed the stand there is not known; the rule that holds the two back is in `bots`.
- **A way off the walk parts the party**: healer to tank in the second gather up to 84 yd (wb), 83 (wc) (i1903tz at most 53, uq 83); wd's third gather 126 yd. No death is tied to it except wf (68 yd from the healer in the third gather).

## Deaths (`tables/deaths.txt`; distances in 3D, sight is not in the death row)

| key, s | member | killer and spell | health over 6 s | ready | healer / tank yd | last own defensive; external |
|---|---|---|---|---|---|---|
| va 802.9 (ridge) | Rogue | The Winter Squall Harsh Winter 1309964, Avatar of Determination Pulverize 1240280 | 634k to 0 | nothing (Feint 4 s, Cloak 31 s; Sacrifice 117 s, Protection 237 s, Lay on Hands 233 s) | 10 / 3 | Feint 3 s before; none |
| vd 1219.6 (stairs) | Rogue | Grizzled Warbringer Poison Spear Volley 1247030, one hit of 909k | full to 0 | **Feint, Cloak, Evasion, Sacrifice, Protection, Lay on Hands all ready** | 8 / 7 | Feint 9 s before; Sacrifice 394 s before |
| vg 402.0 (The Hoardmonger) | Elemental | Hearty Bellow 1235125, Putrid Burst 1245593 | 1041k to 0 | nothing (Astral Shift 8 s; Sacrifice 29 s, Protection 185 s) | 12 / 21 | Astral Shift 190 s before; Sacrifice 260 s before |
| wa 142.5 (second gather) | Rogue | Keen-Eyed Striker Razor Dive 1238439, Spirit of Hunger Feast of Misery 1238725 | 940k to 0 | nothing (Feint 13 s, Evasion 19 s); no external listed | 9 / 9 | Feint 2 s before; none. Healer's Riptide refused for line of sight in the last 10 s |
| wf 229.7 (third gather) | Arms | Earthwhisper Tender Earth Bolt 1241214 x2 | 938k to 0 | nothing (Die by the Sword 27 s); no external listed | **68** / 49 | Die by the Sword 80 s before; none. Healer's Riptide refused for line of sight |

Forbearance on none of the five.

## Stretches over 20 s without a blow (`tables/stretches.txt`)

- Every key: after Sentinel of Winter 20-35 s, the tank walks 450-490 yd to the stairs (`passage`, `crossing`).
- The walk to the valley, 21-56 s (`passage`, `shelter`).
- After The Hoardmonger 22-40 s (the walk; in the +20 keys the tank also waits for the healer: `healers`, `healer_hold`).
- Single ones of 20-46 s: walks to the next pack (`moves`); wd 192-233 s with the healer 69 yd off (`stand none`, `ground_area`); wa 196-225 and wf 323-369 `recovery` after a death.
- wb 2008-2100 s: after the watch ended, no data.

## World update and host (`tables/world-tick.txt`)

Update diff every 10 s: median 10, p95 38, max 87 ms (every 5 s sample: max 235). Host load median 43, p95 62, max 75 on 32 threads (other slices ran). World updates a minute ran from 2057 to 36216. Minutes under 5000, by second of the keys:
about 819-879 (2801), 1511-1571 (4566), 1634-1694 (2057), 1694-1755 (4096). Every key's times carry them.

## Run

Build and revision ok. Offline tests 823240 assertions in 1827 cases passed; `wow-sql-migration check` ok; `tidy gate --base bots --tip 950e6fe1b59` 0 new (13 existing). No `Missing name`, `ASSERT` or `FATAL`.
`mplus-run play` exit 3: the check of the bots gave no answer (keys had started before every party was read). Of the 20 bots compared, 12 were as staged; the differences are versatility, stamina and intellect above the log's and a used weapon oil
(`tables/verify.txt`). `tables/report.md` is made with `--span 0 --no-compare --no-give-up` against uq, tz and uk (tz and uk were cut at 420 s).

`readers/run.py NAME DB` runs a reader on the unpacked archive.
