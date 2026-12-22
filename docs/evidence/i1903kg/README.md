# i1903kg: what a press yields in the opening at the Spirit of Hunger

Den of Nalorakk, the gather before The Hoardmonger at +24, against Warcraft Logs `Rq8vjW6TXLaMwYPA#1` (mplus-ref 26582959).
Second 0 is the stand. Base build 695efd33500. "Logs" are the runs of `docs/reference/mplus/den-of-nalorakk`.

## Result

The Spirit's death did not reach the reference's 31 s. The warrior's damage on it to +31 s rose from 5.3 M to 6.8 M (mean, of
12.7 M); the party's rose from 21.3 to 21.9 M (median), within the spread of the waves.

| | reference | i1903jw gh | control uv | kl | mn | op | qr |
|---|---|---|---|---|---|---|---|
| build | | 0ab8c453429 | base | commits 1-6 | + second boon use | + boon ends at the stand, Killing Spree's first strike | + Unhinged |
| parties / wiped | 1 / 0 | 12 / 5 | 12 / 10 | 12 / 5 | 12 / 5 | 12 / 9 | 12 / 4 |
| Spirit dead by +31 / +60 / +90 | 1 / 1 / 1 | 0 / 3 / 8 | 0 / 0 / 3 | 0 / 2 / 6 | 0 / 2 / 7 | 0 / 0 / 5 | 0 / 2 / 8 |
| median death of those dead by +90, s | 31 | 64 | 84 | 69 | 75 | 75 | 71 |
| damage on it to +31, M | 40.3 | 22.8 | 21.3 | 22.4 | 21.5 | 21.2 | 21.9 |
| damage to +20 / +60, M | 154 / 349 | 121 / 308 | 113 / 277 | 126 / 288 | 103 / 266 | 108 / 274 | 115 / 280 |

The wave gh ran without the base's correction of creature armor (562a87872b2, about 13 % less physical damage), so the control is
the wave to compare with. Waves of one party setup differ widely (op and qr differ by one correction of the warrior: 9 and 4
wipes), so the wipes of one wave prove nothing.

## Causes, by damage lost

1. Presses (reported to the rows' work, below): Execute, Between the Eyes, Ferocious Bite, Rake.
2. Slayer's Strike landed on the enemy the Cleave rolled on: 2.5 of 10.9 on the Spirit, reference 17 of 17. Corrected: 9.3 of 10.8.
3. Single-target casts not at the Spirit: escort and focus orders, reach in the first 5 s. The tank's Keg Smash was aimed at another
   creature than its target (corrected). The rest stays.
4. Versatility: the potion's first stack came 6 s late, Warding Incense was not burnt before the stand (both corrected).
5. Killing Spree and the spent warrior buffs (corrected; the buffs were too strong for us).
6. Unhinged: Sweeping Strikes doubled Bladestorm's Mortal Strikes and spent its stacks on them. Logs: 0 of 385 on two enemies
   (pressed Mortal Strikes: 197 of 654). Corrected: 59 of 59 on one enemy at dummies.

Warrior hit sizes over his own swing agree with ten logs (`arms-sizes.txt`) within 11 % for the single-target abilities. Concussive
Slam (0.68) is i1903kd's correction. His swing is 0.8 to 0.9 of the reference's under the same buffs (`readers/state.py`).

## Wave mn: a regression found and corrected

The second boon use left its Druid waiting for clear ground after the stand had begun: 5 of 12 Ferals pressed Incarnation at
15 to 24 s (`waves.txt`, "Feral late"). A use not begun at the stand now ends. In op and qr 3 of 12 Ferals still were late
(8 s or more), as others in uv and kl (1 of 12 each).

## Files

`waves.txt` every party; `causes.txt` hits, size, critical share by ability, control and last wave; `arms-sizes.txt`; `dummies.txt`;
`checks.txt`; `final.check`; `readers/` (with `../i1903jo/readers/rd`, `mk.py`, `effprio.py`); `dummies.stage`, `wave.sh`; raw files in
`RAW-WINDOWS.md`.
