# Slow stops, chain reach and hits in flight

Base 01c75263ba1, played revision bb31674594c8, `Bot.AI.IntervalMs = 25`, `MapUpdate.Threads = 8`. One wave: 28 parties of the
BLOOD route (`wave.stage`, copies of i1903wo's qa, qb, qc, qh, qi, qj), +21, from the gather before the pull with two Stormbound Mystics to its end.
Raw files: `RAW-WINDOWS.md`.

## Result (`tables/compare.txt`, `tables/pair-ours.txt`)

| | this wave | i1903wo, blood route | stored logs |
|---|---|---|---|
| Arc Lightning completed | 0 of 115 | 4 of 87 (p 0.033) | 1 of 174 (p 1) |
| Lightning Bolt completed | 3 of 322 | 38 of 277 (p 9e-11) | 55 of 422 (p 2e-11) |
| plays with a death | 1 of 28 | 1 of 18 (p 1) | |
| fight, median / worst | 144.8 / 153.9 s | 148.2 / 181.9 s (p 0.020) | |

i1903wo differs from this build by every change landed between them (the kick round of i1903xk, the 25 ms turn), so the table does not
credit this branch's changes with the difference.

## What the changes did in the wave

- **Slow stop before an interrupt: never ordered.** Every `stop_order` has `before_kick` 0 (`tables/slowstop-ours.txt`, 12 Capacitor Totems). Of the 115
  casts, 5 began with an interrupt ordered 1.25 s or more away and the totem ready; in all 5 at least four of five quick stops (Storm Bolt, Blind,
  Kidney Shot, Hammer of Justice, Shockwave) were off cooldown (their reach was not read), and the rule leaves such a cast to a quick stop that can still come. Its logic is covered by unit tests only; the wave shows no harm and no use.
- **A stop under way**: no second stop was ordered on a cast after the totem stood (2 of 20 presses in i1903xk, `tables/slowstop-i1903xk.txt`).
- **Hits in flight**: 1785 timeline entries of source `flying`. No healer died; no controlled comparison was played.
- **Chain reach**: `Spell::SearchChainTargets` measures a jump with `IsWithinDist`, between the edges of the two units, in three dimensions;
  the projection does the same (unit tests).

## Primal Echo 1246957 (`tables/echo-logs.txt`, `tables/echo-ours.txt`)

In 19 stored logs it struck the healer in 145 of 158 casts, at a median of 8 yd from the caster and as far as 49 yd: its radius is 60 yd, it is healed
through and not walked out of. The Paladin's 29 yd from the tank did not matter. First hit of maximum health, healer: logs median 0.44, ours 0.37.
The cause of the xj death: Lay on Hands' aura 61988 barred Divine Shield (the death row read the list after the death had removed it), and the
healer gave Blessing of Sacrifice away while a Lightning Bolt was in flight at it, which the projection did not hold because the cast had ended.

## The one death (`tables/deaths-ours.txt`, `tables/below-ours.txt`)

yn 157.9 s, Mogrunyn (Elemental), Magma Totem's Searing Magma 1246825 after four Primal Echo hits; health 627k, 619k, 481k, 340k, 203k, 85k over the last 6 s.
Astral Shift used 18 s before (72 s left), the health potion used at 152.87. Blessing of Sacrifice stood ready: refused at 152.60 for line of sight.

First cause: at 132.73 s the Paladin stood on the stairs at (4868.43, -4849.22, -54.14) and the steering read a hover over water (`steer` row
`why: water_hover`, ground -61.02): it launched a fall to -60.17, through the stairs. From there it had no line of sight to the pack's floor: 12 casts refused for
it in the play. `BotSteer.cpp` guards the `hover` case with `OnFloorSeam` and the `waterHover` case not. It is the only such fall in 28 plays.

## Readers

`python3 -I readers/run.py READER ARCHIVE [LETTERS]`, `WINDOW=1` to read each play to the pack's end: `pair`, `keeper`, `slowstop`, `deaths`, `below`, `echoours`;
`compare` takes two outputs of `pair`; `echologs` reads the stored logs.
