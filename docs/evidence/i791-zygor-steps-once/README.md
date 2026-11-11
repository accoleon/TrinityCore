# i791-zygor-steps-once - bots play each Zygor step of a route once (slice-i791, bots 66eede7400)

No source change: the slice tree is `bots` as it is; the slice imported live's compiled guide tables at `stack.sh new`.

Bots (`.bots create random <race> 1`, `.bots mode staged`, `.bots goal questing`, `character level`):
- Magis - Orc warrior, level 20, `.bots guide stage Magis 0 Leveling Guides\Pandaria (10-70)\The Jade Forest (10-70)`
- Alfruend - Night Elf warrior, level 80, staged at step 0 of `...\Argent Tournament Grounds\Valiant Rank Dailies`
- Carlin - Human warrior, level 80, staged at step 0 of the same route (counterfactual)

Extra GM setup, outside the step-order mechanic:
- route stops before the first step (Magis `no_route` Durotar -> map 870; Alfruend `hop_failed` in Teldrassil;
  Carlin `hop_failed` in Icecrown): `.bots teleport <bot> creature <step-0 giver>` (55135 / 33625), `.bots resume`.
- the routes carry no step for the first accept's prerequisite: `.bots quest <bot> reward` 29690 (Magis),
  13679 (Alfruend, Carlin).
- General Nazgrim (55135) of step 0 stands on the Hellscream's Fist deck (z 321, phase 1767): Magis teleported
  onto the deck, then re-staged at step 0 (05:16:28 UTC).
- 31765 Paint it Red! is a gunship-cannon objective: `.bots quest Magis complete 31765` (05:27:40 UTC).

Files:
- `acceptance.check` - oracle, vplan census and observables 1, 3, 4 (`observe slice-i791 check --since-boot`): 11 passed.
- `step_opens.py` - reads one bot's `Guide.step.open`/`jump` events (telemetry JSON) and counts step_order
  regressions, opens outside a step_order band and opens naming a forbidden quest.
- `magis-jade-forest.txt` - observable 2 from the last stage: 12 opens, step_order 0..6, 0 regressions,
  0 of the 58 Alliance-only quests. `magis-jade-forest-all-stages.txt` - every stage: its one regression is the
  GM re-stage to step 0 at 05:16:28.
- `alfruend-valiant.txt` - observable 3: 3 jumps 0 -> row 103 (step 52), 19 opens, step_order 52..58, none outside 52..103.
- `carlin-valiant.txt` - observable 4: no jump, 20 opens, step_order 0..6, none outside 0..51.
