# What the five members do outside their bursts: Den of Nalorakk, route `blood` at +21

Wave: 14 whole keys at once on commit eb3efa3cc1b (`set.stage`, parties ua to un). Result: **fail** (damage outside the bursts, deaths). The tip of the branch
differs from the wave's commit: the Arms rows are taken out again, because the wave refutes them.

| check | wanted | result | |
|---|---|---|---|
| Elemental, damage a second outside the bursts at the same places, median | +6 % | +4.0 % (by place), +1.4 % (by place and creatures struck) | fail |
| Arms, the same | +6 % | -0.3 %, +0.4 % | fail |
| key time, median, against i1903tl's `blood` keys (1833 s) | 40 s shorter | 1723 s, 110 s shorter; see "What the time says" | pass |
| deaths | no more than theirs (1 of 7 keys late, no death in a timed key) | 6 deaths in 4 of 14 keys, all 14 in time | fail |
| wipe | none | none | pass |

`tables/check.txt`, `keys-after.txt`, `keys-before.txt`, `deaths-after.txt`. Outside the bursts: from second 20 of a stand and of a place, without the 20 s (or the spell's own length) after a
member's major cooldown, the member alive, the party striking for 0.2 M a second and more.

## What the time says

i1903tl ran on efecb5d1db14, twelve commits before this branch's base. Two other waves ran `blood` at +21 on this base (6c967d24cbc) with changes of their own:
i1903uh (healing only) and the `blood` keys of i1903uj (burst code).

| against | keys | median | this wave is shorter by | rank permutation, two-sided p |
|---|---|---|---|---|
| i1903tl | 7 | 1833 s | 110 s | 0.01 |
| i1903uj `blood` | 7 | 1806 s | 83 s | 0.08 |
| i1903uh | 7 | 1736 s | 13 s | 0.54 |
| the two controls together | 14 | 1775 s | 52 s | 0.14 |

So the 110 s are not the effect of this branch: most of it comes with the base, and what is left is not proved. Deaths on the same base: i1903uh 3 in 2 of 7 keys, i1903uj 15 in 5 of 7,
this wave 6 in 4 of 14 (`deaths-controls.txt`).

## The gaps, ranked

Ours before = i1903tl's 7 `blood` keys; logs = the stored Den runs with that specialization.

| # | gap | before | logs | after | state |
|---|---|---|---|---|---|
| 1 | Warding Incense 1271545 (+5 % versatility, 10 min), share of combat seconds outside the bursts (Arms) | 9 % | 63 % | 46 % | changed, works |
| 2 | Elemental: free spenders a Flowing Elements 1300219 (two stacks) | 1.46 | 1.81 to 1.98 | 1.85 | corrected |
| 3 | Arms: seconds a key without an attack | 56 | 17 | not read again | open |
| 4 | Arms: Heroic Strike of Master of Warfare 1269391 in packs of 5 and 6, a minute | 5.4 | 6.2 | 4.2 | rows tried, no effect, taken out |
| 5 | Elemental: Elemental Blast at one target, a minute | 5.5 | 6.5 | not read again | part of 2 |

The Blood Death Knight, the Subtlety Rogue and the Holy Paladin are level with the logs or above at the same count of creatures (`sustained-before.txt`). Most of the rest of the party's
difference is how many creatures are struck at once, not what is pressed.

### 1. Warding Incense

16 of 17 logs burn it, 12 of them twice. Six of seven earlier keys ordered the Rogue to the second incense within 0.3 s of The Hoardmonger's death; in five of the six the order was withdrawn
1.1 to 4.8 s later, because the tank began to draw the next gather (`incense-orders-before.txt`). At the first incense the Rogue passes 7 to 12 yd from it and the limit was 5.

Now a member that set out between two pulls goes on while the tank only draws and nothing attacks it (`BotDungeonPrepRules::FetchGoesOn`), and the limit in passing is 15 yd. All 14 parties burn one:
7 at second 26 to 28, and those 7 less ua burn the second after The Hoardmonger; the other 7 burn their first at second 97 to 135 and have none after second 697 to 735
(`incense-after.txt`; ua's ends at 626).

A blow with the buff is worth 1.035 (Arms) to 1.066 (Rogue) of the same blow without it in the control keys (`incense-effect.txt`, by place, spell and critical strike). Against the controls, which
hold it in 13 and 24 % of the seconds, 46 % is worth 1 to 2 % of the damage, which is about what the check shows.

Still lost: in 6 keys the first use fails. In uj, ue, ug, ul and um the user waits for a projected hit (`hit_wait`) or is attacked until the order ends, in ub a hit breaks the cast.
In uc no order is given.

### 2. Flowing Elements

One Lava Burst under Purging Flames 1259491 took both stacks: the Lava Bursts it fires at other enemies are casts of their own (285452), and 1300219 may proc from procs. Without Purging Flames a
press always took one stack (12 of 12 and 108 of 108), with it both in 59 of 72. `spell_sha_flowing_elements` leaves out the Lava Bursts that carry Purging Flames' or Ascendance's
effectiveness. A key has 64 to 74 free spenders instead of 55 to 62 (`flowing-elements.txt`).

### 3. Arms without an attack, open

Out of reach and walking 41 s a key, most in the snow field (11 s), on the ridge (10 s) and at Nalorakk (6 s). In the snow field and on the ridge the long ones are 95 to 164 yd behind the tank's next draw;
at Nalorakk they come with `avoid.hazard:reach_seen` (`arms-idle-before.txt`). No single cause is proved, nothing is changed.

### 4. Heroic Strike in Arms' packs, refuted

The rows ahead of and behind the Cleave on cooldown changed no count (3, 5 to 6, 7 to 9 creatures: 5.3, 4.2, 5.4 a minute; the controls 5.1 to 5.6, 4.2 to 5.3, 5.6 to 6.1). Fervor of Battle's Cleave casts the
strike by itself on three and more, which may be what spends the upgrade first; that is not read.

### The causeway

Why the Warrior falls from 901 to 784 k a second there is not found: i1903tx's staged causeway was not read, only its place in the whole keys.

## Deaths

| key | second | member | killing blow | ready |
|---|---|---|---|---|
| ua | 897 | Elemental | Terra Rumbler 241911, Rumbling Ward, after Pulverize and Glacial Tomb | Blessing of Sacrifice, Lay on Hands |
| ua | 959 | Holy | Avatar of Determination 241869, Glacial Tomb, after Pulverize | nothing |
| ub | 90 | Elemental | Keen-Eyed Striker 241816, Razor Dive, 7 hits | Blessing of Sacrifice, Lay on Hands |
| ub | 933 | Elemental | Avatar of Determination, Pulverize | Blessing of Sacrifice, Blessing of Protection, Lay on Hands |
| ui | 919 | Elemental | Avatar of Determination, Pulverize | Lay on Hands |
| ul | 1654 | Arms | Echo of Nalorakk 247301, Spectral Slash, 3 hits | nothing |

Four of six fall to the Avatar of Determination and Terra Rumbler pack at seconds 897 to 959, as do members in the control keys (`deaths-controls.txt`, both routes of i1903uj).

## Server

World update diff over the whole wave (`wave/tick.txt`, 294 samples from the first second on): median 10 ms, p95 51, max 227; i1903tl 1, 38, 85. Other slices ran on the host at the same time.

## Not done

`mplus-compare all` ran for 22980036 only, without its healing and buff pages (not stored). Log 26968381 was read with the readers here, not with `mplus-compare`. Gaps 3 and 5 were not read again on the wave.

## Files

`readers/run X.py` runs a reader (`SH_TMP` names its cache): `out.py` the tables by place and creatures, `cmp.py` the check, `rate.py` hits and damage a hit, `vers.py` the incense's worth, `incense.py` who holds it when,
`flow.py`, `over.py` and `pf.py` Flowing Elements, `presses.py`, `why.py` the seconds without an attack, `deaths.py` and `keys.py` of i1903tl. The archive: `RAW-WINDOWS.md`.
