# Den of Nalorakk, route log-22980036: the Grizzled Warbringer and the upper stairs' pack passed unseen

## First wave

One wave of 14 parties on fa377f12c41, staged at the death of Sentinel of Winter, played to second 430.
Check: at least 12 of 14 parties pass both the lure (passage 3) and the long Shroud of Concealment (passage 4). **Not met: 6 of 14**
(aa ab ac ad ak am). Lure 13 of 14, Shroud 7 of 14.

| median seconds (range) | first blow, lower pack | Loa Speaker Nanea | Nalorakk | deaths before Nalorakk |
|---|---|---|---|---|
| the 6 parties that passed | 68.1 (63.8-73.6) | 170.0 (160.8-183.7) | 292.0 (278.9-306.2), 5 parties | 6 members in 3 parties |
| the 8 that did not | 110.8 (105.6-120.4) | 212.1 (207.6-218.6) | 323.4 (320.4-344.6) | 0 |
| all 14 | 107.0 | 208.8 | 320.6, 13 parties | 6 members in 3 parties |
| stored set i1903yx, 14 parties | 111.1 (105.0-121.3) | 210.1 (193.5-221.3) | 344.5 (324.8-359.9) | 0 |
| the log | 57 | 132 | 251.5 | |

i1903yx is full runs measured from the end of Sentinel's fight; this wave is staged at that point.

## Second wave, 7489ebef195, same stage

Check met: **12 of 14** parties pass both (not ag, ai). Lure 13 of 14, Shroud 13 of 14.

| median seconds (range) | first blow, lower pack | Loa Speaker Nanea | her defeat | Nalorakk | her defeat to Nalorakk | deaths before Nalorakk |
|---|---|---|---|---|---|---|
| first wave, 6 that passed | 68.1 (63.8-73.6) | 170.0 (160.8-183.7) | 250.9 | 292.0 (278.9-306.2), 5 parties | 42.1 (36.1-54.1) | 6 in 3 parties |
| second wave, 12 that passed | 63.6 (61.8-73.7) | 162.3 (154.6-171.3) | 248.8 | 296.2 (284.0-321.7) | 50.1 (41.5-67.0) | 1 (al) |
| second wave, all 14 | 63.7 | 163.6 | 251.2 | 301.3 (284.0-389.4) | 50.1 | 2 in 2 parties |

The parties that did not pass:

- ai, lure: the Holy Paladin's Blessing of Protection sets off Seriously Sharp Seashell 1292299, a bleed on itself; a tick of that sets off Divine Inspiration
  432964, whose free armament heals the party (Hammer and Anvil 433722), the luring Death Knight included, and brings the Paladin into the fight. The same
  in al of the first wave (Holy Bulwark). Nobody presses it. The bleed ran in 4 of 28 lures, 2 of them failed.
- ag, Shroud: Ruthless Totemcaller 11000644 noticed the Rogue at 4.3 yd in its front half. The Rogue walks in its own Stealth (158185), which hides it less
  than the Shroud's 115834 hides the others.

Loa Speaker Nanea: nobody followed the tank or died to that. The tank left before her defeat in 2 of 13 parties (aa, aj); her third Volatile Totems land about
79.6 s into a fight of 85 s and keep it there. The time from her defeat to Nalorakk is 8 s longer than in the first wave.

Deaths: al, the Rogue at 297.4 s, Arc Lightning 1297778 at full health while the carried pack stands (as am in the first wave); ag, the Holy Paladin at 295.0 s, Nanea.

After this wave the Shroud's way was moved to 5.0 yd from 11000644 on both its sides; **no wave has run on that**.

`wave2/` holds the second wave's `results.txt`, `times.txt`, `woken.txt` and `nanea.txt`; `nanea.txt` here is the first wave's.

`results.txt` the passages, `times.txt` the seconds and deaths per party, `woken.txt` what woke in the Shroud, `shroud-walks.txt` each member's yards
along the way, `readers/` their scripts (i1903ze's; `sum.py` read deaths under an event name that does not exist and always gave 0, corrected here).
`guide.diff` and `compiler.diff` are the root repository's side.
