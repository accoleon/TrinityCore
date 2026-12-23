# The puller's own walks, waits, strikes and taunts

Input: the eight full keys of `docs/evidence/i1903mj` (raw files in `RAW-WINDOWS.md`). Readers take the pickles of
`docs/evidence/i1903mj/readers/mj.py` (run 3) and the tree. No party ran on the corrected build: every "after" is a replay.

| case | cause | correction | shown by |
|---|---|---|---|
| ba 473 s | the way lane left the puller out; its walk plan ended in `combat` over a flag nobody's hit had renewed for 32 s | `BotWayRules::LeadsPuller`: the lane leads the puller on a chase or a gate's walk that no plan of its own keeps clear | `Group.way.round` of the tank |
| bc 554 s | the walk to a gate's spawn, no draw: `DrawHolds` is not asked, `WalkHolds` refuses in combat | the same; the flag itself ends after 3 s in the base (`Group.pull.flag_ended`) | the same, `Group.pull.patrol_pass` |
| cb 209 s | `DrawHolds` counted the leftover of the pull before as a fight | only a fight besides the leftover counts; such a wait is at most 12 s | `Group.pull.patrol_pass` `walk=draw` `in_combat=true` |
| aa 133 s | the tank cast nothing at the Tender: the Core Rune went to the caster's victim, which did not fight yet, and the first Lingering tick a second later triggered the worn proc | `RuneEnemy` takes the victim only when it is in combat | no `damage.done` 1286970 on a creature before its `pull.engaged` |
| bb 324 s, bc 423 s | Death's Caress from afar; in bb the Lingering tick a second later triggered the proc | `BotAreaReach::HoldsTank`: the tank's strike from beyond melee is held up to 3 s | `Group.pull.open_refused` `kind=proc_area` of the tank |
| ba 474 s | its own planned pull, released as the Spirit joined | the first row | |
| bb 2421-2435 s (not ab) | the Shroud stayed on the party 11.9 s after the passage ended `woken`: the hidden tank's threat is offline; and the taunt went to its own victim without a comparison | `EndsConcealment`; `TauntsAnotherFirst`; a creature that cannot swing has no swing share | `Group.passage.uncover`; the taunt's `rotation.cast` rows |

Files: `draw-waits.txt` (the wait's cost), `walks.txt` (ba's detour, bc's wait), `tank-strikes.txt`, `concealment.txt`, `unit-tests.txt`
(run on a small stand-in for Catch2's macros, not on Catch2).

Limits:

- `draw-waits.txt`: only 8 of 55 overlap openings have rows that place a patrol; the mean over every place of the patrols covers the rest.
  Flat ground, no line of sight.
- `walks.txt`: bc's route past the join is not recorded. If it goes on 40 yd in the same line, no wait up to 20 s avoids the patrol.
- `tank-strikes.txt`: a neighbour is known only when it joined within 120 s, so the held strikes are a lower bound. `rune.py` lists
  strikes with no other hit of the party before; a taunt or a pull row may still have come first.
- The taunt's order is tested on values, not replayed: the rows do not hold every loose creature at each taunt.
