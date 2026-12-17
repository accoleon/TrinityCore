# i1781a: the controller's leader posts its orders to raid chat while a human is in the group

Slice i1781a, base `a98068bc40` (bots tip). Raw windows: `RAW-WINDOWS.md`. Scripts: `scripts/human_kick.py` (the
human's input: the client's kick key and its position, GM `.appear` only), `scripts/chat_vs_orders.py` (per pull:
chat lines against the party's order rows). Unit tests: `unit-tests.txt`.

## Staging

The client character Andra (level 90 Retribution Paladin, Alliance) joins a staged raid finder raid of 24 bots
(`.group join <leader> Andra`, `.appear <puller>`) as its 25th member; a copy of 25 bots runs beside it with no human.

| raid | stage | human | pulls |
|---|---|---|---|
| ha | `lost-explorers-24.stage` (Horde races) | - | parked: a Horde raid cannot take Andra |
| hb | `lost-explorers-24-a.stage` | Andra | none: the run stood down on its human leash (Andra followed the leader, not the puller Feldridelxhb) |
| hc, hd | `lost-explorers-25-a.stage` | none | 2 (hd), 1 (hc) The Lost Explorers kills; then Sszorak 3, 5 |
| he | `lost-explorers-24-a.stage` | Andra | 4 The Lost Explorers kill |
| ka | `nekzali-24.stage` | Andra (`.cheat god on`) | 6 Nek'zali kill |
| kb | `nekzali-25.stage` | none | 7 Nek'zali kill |

`*-a.stage`: the reference's Horde races swapped for an Alliance race of each class (Andra is Alliance); the rosters,
specs, talents and gear are the reference's.

## Chat lines against the board (`chat-vs-orders.txt`, `.json`)

| pull | human | result | deaths | orders issued | chat lines | lines matching an issued order | kinds issued without a line | orders named |
|---|---|---|---|---|---|---|---|---|
| 1 Lost Explorers (hd) | no | kill 129.8 s | 0 | 82 | 0 | - | - | 0 |
| 2 Lost Explorers (hc) | no | kill 126.5 s | 0 | 119 | 0 | - | - | 0 |
| 4 Lost Explorers (he) | Andra | kill 132.1 s | 1 (Andra, Throw Junk, 30 s) | 73 | 27 | 27 | none (kick, external, group_cooldown, target) | 58 |
| 6 Nek'zali (ka) | Andra | kill 146.5 s | 0 | 210 | 41 | 41 | none (stand, target, group_cooldown, external, dispel, walk_out, soak) | 157 |
| 7 Nek'zali (kb) | no | kill 140.3 s | 0 | 204 | 0 | - | - | 0 |

Over the whole slice log the controller's chat rows are party 10 (raid he, 50 rows with the trash) and party 5
(raid ka, 51 rows); no other party has one (`select ... from event where type='chat' group by party`). An order
not named in a line was held back by the throttle: its moment passed (`expired`) or its line repeated the label's last.

The client side (`client-chat.check`, 3/3 PASS): Andra's `CHAT_MSG_RAID` recorder held 49 lines in the window
06:25:58-06:29:17 UTC, the server's 48 `Group.controller.chat` rows of party 5 in that window plus one guide line
(`kill Gorefang the Reaver`); 41 of them arrived as secret values (inside the encounter).

## Human cover

- **Soak, never issued**: Nek'zali's first Hungering Pyre (pull 6, cast 41862, planned at 68.4 s):
  `Group.controller.soak` planned 13, ordered 11, unordered 2, hits 13. The driver had put Andra beside the other tank
  Thaedrelxka at 65.3 s (`human-ka.txt`; a gap of 3 s with no order of the party reads as out of the fight), and
  `.appear Doukrathka` (the marked tank, the circle's centre) landed at 70.1 s, 1.7 s after the plan. The two unordered
  hits are not named by the row; a tank standing in the circle and a human are the two members the planner counts
  without an order, and Thaedrelxka and Andra stood together there. The no-human pull 7 ordered 13 of 13 on its first
  Pyre (cast 40603). The second Pyre of pull 6 (cast 49859) ended before it landed (all 11 orders `cancelled
  cast_ended`). No `Cancelled{covered}` soak order occurred on the server (Andra was inside the circle before and
  after the plan); the walk-in path is the unit test `Soak planner: a human who walks into the circle ...`.
- **Kick**: no human kick landed. The bots' planned kicker fires 7-38 ms after its order is issued (pull 4 orders 135,
  151, 164, 172: accepted 7-11 ms, fired 29-180 ms after issue), and the order is issued at the cast's first planner
  tick (no predicted order on Icebound Flames); the driver pressed 32-200 ms after the order row (`human-kick-he.txt`),
  and in pull 4 Andra was dead from 30 s. No doubled kick in any pull (`doubled kicks 0`). The cover path (a human's
  landed kick recorded as hers, the bot's order `cancelled other_interrupt`, nothing issued on the closed cast) is the
  unit test `Kick board: a human's landed kick ...`.
- **External**: pull 6 lines `External: Flolarsiarka Guardian Spirit on Andra`, `External: Vlishougelka Blessing of
  Sacrifice on Andra`: the bots covered the human; she cast no external.
