# Den of Nalorakk: the patrol rule, the run back and the gate's own use order

Offline replays of the changed decisions over the eight keys of `docs/evidence/i1903mj` (their key levels are in `gate.txt`). They state the order the rule gives, not what the party's run would have become. No key was run with the changed code.

| file | what it holds | reader |
|---|---|---|
| `moves.txt` | each `patrol_moves` / `patrol_taken` order: whether the tank and any creature hit each other within 3 s, and whether a Spirit joined within 30 s | `readers/moves.py` |
| `orders.txt` | each pull opening near a patrol: wait ordered before (12 s, asked once) and after (45 s, asked again, the waiting place tested), then the same for every place of the patrol's lap | `readers/order_replay.py` |
| `runback.txt` | the run back of the wiped +20 party: the hold the new rule gives | `readers/runback_replay.py` |
| `gate.txt` | gate picks that turned to another spawn with no use between | `readers/gate_replay.py` |
| `unit-tests.txt` | `BotPatrolRules.cpp` whole, `BotGateRules.cpp` without three cases that need the core's headers, on a stand-in for Catch2's macros | |

The replays simplify: a patrol's place comes from its waypoint path with a fitted phase, reach is 16 yd (plus 8 yd at the stand),
sight is not tested, and the run back walks straight lines between the route's points at 7 yd/s.

`runback.txt` fits the Spirit's phase on three places recorded in the first 55 s and carries it on to 368 s: its hold shows the rule's order, the seconds are not measured.

The walk back of party ba at 449 s has no order of its own in `moves.txt`: the spot was chosen at 428.1 s, (4188.6,-5181.8), and taken up again by
the combat flag of the next pull's opening at (4192,-5130). `BotPatrolRules::KeepsSpot` ends a spot with the fight it was chosen for.
