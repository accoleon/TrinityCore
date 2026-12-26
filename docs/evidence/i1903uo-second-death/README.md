# Second deaths, the walk to the corpse and the way back (Den of Nalorakk +21)

Result: the Check fails. 14 parties of `blood`, wave on 455bf2c141b. The head b5932040b74 adds one rule and was not played.

| check | result |
|---|---|
| staged deaths | 35 of 35 |
| member back with its party, no creature woken | 14 of 14 parties (a Snake, creature type critter, is left out); a member released behind the party needed 54 s (pc) and 124 s (pd) |
| no raise into strikes that kill within 5 s | none seen: no unstaged death within 5 s of a raise |
| Nalorakk after Loa Speaker Nanea | median 183 s; i1903tl 136 s, its `blood` keys about 150 s: within 60 s |
| The Hoardmonger after the second gather | median 261 s; i1903tl 219 s over both routes, its `blood` keys about 158 s: 103 s later than the same route: fails |
| heal within 2 s after the fight, below 80 percent | one case of 3.0 s (pc, tank, 61 percent, 514 s): fails |
| mount cast while a member bleeds | none in the samples |

Seconds from death to raise: `tables/wave-455bf2c141b.txt`. Logs: median 3.7 s, p90 13.1 s, max 33.9 s (`tables/raises.txt`).
The logs do not show what the other players do meanwhile; that question stays open.

## Causes
- Result 132: Raise Ally, Rebirth and Soulstone leave aura 160029 on the raised player for 60 s, through its revival and next death, and
  Intercession (391054) excludes a target with it. `spell_gen_resurrecting` removes it once the player lives. Seen in play: Intercession
  raised a member 6.7 s (pe) and 3.6 s (pg) after a Raise Ally (`tables/mark.txt`, staged after the wave's window). Redemption and Ancestral
  Spirit have no such exclusion, so their raises show nothing here. The logs hold no second raise of a player within 77 s: no witness.
- Nobody walks to the corpse: the point kept the place of the first death. It follows the corpse now.
- The way back: the walk clock teleported a member past the pack that the way lane had held it before.

## Open
- Why `way_shut` was false in the stopped wave's party pb with a Keen-Eyed Striker on the way (`tables/stopped-wave.txt`): not proven. The
  berth is wider now; no such death came again, which does not show why.
- pb, pe, pg: the first death was released 1.5 to 2 s after it, with a charge left and a carrier 27 to 78 yd away, because the last charge is kept.
- What makes The Hoardmonger late beyond the fight of a raise: not measured.
- A warlock's portal and a meeting stone in a running key were not checked.
- pd wiped at 704 s, after its window.

## Files
`set.stage` the parties; `readers/kill.py` the staged deaths, `readers/mark.py` the raise mark test (last form: healer of pd, pe, pf, pg),
`readers/second.py` deaths, returns, gates; `tables/stopped-wave.txt` the first wave on 0adb138a740, stopped after five parties.

## World update diff
From the wave's first second, 200 readings about 6.5 s apart (`wave/tick.txt`, archived): median 1 ms, p95 32 ms, max 1678 ms, once, 302 s
into the wave while parties were still being staged; its cause was not looked for. The readings are samples: a peak between two can be missing.
