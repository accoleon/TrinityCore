# Cryo Surge of the Glacial Revenants: seven +20 logs (36 for the picks) beside 97 of our keys

Cryo Surge 1239860 is an instant aura of 10 s (magic, no interrupt, no stop) whose every tick, the first with the aura, strikes round the bearer (1239871).

| | logs | ours before | table |
|---|---|---|---|
| begin of a cast, seconds from cast to first hit | none, 0.0 | none, 0.0 | `surge-before.txt` |
| casts a key, seconds an aura stands (median) | 12.4, 1.6 | 10.7-22.2, 0.4-0.8 | `surge-before.txt` |
| 4 s windows with two or more hits on a member, a key | 24.0 | 9.1-24.2 | `surge-before.txt` |
| another Revenant within 3 s picks the same member | 1 of 53 | 75 of 210 | `again-logs.txt`, `again-before.txt` |
| the same Revenant's next pick is the same member | 7 of 214 | 219 of 865 | `again-logs.txt`, `again-before.txt` |
| neighbours struck from more than 4.5 yd | 0 of 204 | 31 % of 3534 | `reach-before.txt` |
| neighbour hits at the aura's first tick | 1.13 | 1.90 | `target-before.txt` |
| the same inside 4 yd at age 1, 2, 3 s | 0.96, 0.44, 0.33 | 0.37-0.84, 0.33-1.29, 0.18-1.73 | `size-before.txt` |
| bearer's defensives in the 3 s before a cast | 4 in 87 casts (base rate 3) | 0.05 a cast | `size-before.txt`, `answer-before.txt` |
| none pressed by 3 s, aura 2 s or longer | 49 % | 49 % | `answer-before.txt` |

## The deaths
19 first deaths between 600 and 1400 s have it as the largest share of the last 4 s (`deaths-before.txt`, `ready-before.txt`, `standing-before.txt`):
8 members carried two or three auras at once, 6 one of their own, 5 stood beside a bearer.
Something was ready in 8 of 19 (`lastuse-before.txt`): Die by the Sword in 2, Rallying Cry in 2, Alter Time and Prismatic Barrier in the 3 deaths of a Mage,
Spell Reflection and Fade in 1 each. Ice Cold, Desperate Prayer, Evasion, Cloak of Shadows and Astral Shift were on cooldown in all.
Maximum health was 90 to 100 percent of the member's median. 65 and 81 percent come from a comparison with its highest value, which a passing buff had raised.

## The two corrections
- The pick: a Revenant's cast passes over the member another Revenant or its own last cast struck (`cryo_surge_target.h`, `spell_den_of_nalorakk_cryo_surge_pick`).
- The reach: 1239871 strikes within 4 yd of the member's centre, not 4 yd and the combat reach (`spell_den_of_nalorakk_cryo_surge_burst`, `bot_hazard_spell_area.by_centre`).

A forecast from the cast is not built: there is no cast ahead of the aura, and logged members press nothing ahead of it.

## The wave: 12 parties (`set.stage`), revision eea798c7618e, 900 s each
| | logs | ours before | wave | table |
|---|---|---|---|---|
| another Revenant within 3 s, same member | 1 of 53 | 75 of 210 | 3 of 18 | `again-*.txt` |
| the same Revenant's next pick, same member | 7 of 214 | 219 of 865 | 13 of 116 | `again-*.txt` |
| neighbours struck from more than 4.5 yd | 0 of 204 | 31 % of 3534 | 0 of 291 | `reach-*.txt` |
| casts a dispel stopped, median key | 78 % | not computed | 85 % | `rates.txt` |
| 4 s windows with two or more hits, a cast, pooled | 1.93 | 0.83-1.15 by set | 0.88 | `rates.txt`, `surge-before.txt` |
| keys without a death in the window | | | 9 of 12 | `window-wave.txt` |
| deaths with Cryo Surge as the largest share | | | 3 | `window-wave.txt` |

The windows with two or more hits a cast did not fall below the range of the older sets.
The 3 repeats within 3 s are all in key i4, after two of its five members had died. The wave also runs the changes `bots` gained after the older sets, so
the difference from them is not this change's alone. The check fails: it asks for 10 keys and for no such death.

The three deaths each have one aura that stood 6 to 10 s:
- i1 348 s: the healer had died at 277 s to a Frigid Mauler and two Frostfangs and was running back from the entrance.
- i4 196 s: the healer bore it for 8 s and dispelled it as it died; two members were dead since 163 s (Rumbling Ward 1296519). Two Frostfang blows took 541 thousand in its last 0.3 s.
- i10 451 s: Cleanse was ordered four times in 6 s and three orders ended as `busy`. The rotation's `interference` gate refused it at 7 to 11 yd.
  The Winter Squall stood in Harsh Winter 1309951 a second before, and the healer did not. Who stood in that cloud during the aura is not recorded, so the cloud is the likely cause, not a proven one.
