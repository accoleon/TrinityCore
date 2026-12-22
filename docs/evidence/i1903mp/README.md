# Target orders a member can carry out

Code work: no party ran on the corrections. The last build compiled, booted and runs the branch's commit; the changed planner paths need a dungeon party and were not
entered on the server. Before: archives of Den of Nalorakk parties on older builds.

| archive | run: build |
|---|---|
| kp | 3 bc0dd7e8267a, 4 831639ee0c62, 5 dd89021a74c4, 6 21ae53791a0d, 7 c34e92e0657f |
| ky | 5 0849accb432f |
| lg | 3 d6ad1d2580ab, 4 2fa4f9978d14, 5 ae5cc0c0d3ff |
| lz | 2 ebff4a6ad228+, 3 and 4 b986eb6ec03f+ |
| la | 2 8b032a01b67d+, 3 c7be717a885a |
| lw | 3 84ba84287691+ |
| mj2 | 3 4e9c0cc22f70, the newest, a few commits before this branch's base |
| ea | 50 1f42f23b4155, the oldest |

Left out as corrected in the base: the attack and drop of one Glacial Tomb every 10 ms in ea (`drop` "it targets nobody while another creature is hitting a party member").

Files, each written by the reader named (usage in its first lines):

- `orders.txt`, `orders-spec.txt` (`orders.py`): orders per creature and role, and per specialization. `landed` and `missed` are the board's; specialization 0 is a bot
  absent from the archive's encounter table.
- `causes.txt` (`causes.py`): the orders without a hit by what held the member, a replay of the orders and not of the fight. `other` is not explained by a held member; `next.txt`
  (`next.py`) shows most of the short ones are followed at once by an order on another creature.
- `life.txt` (`reflife.py`, then `life.py`): seconds a creature lived. The first block is 8 logs of +18 and +19 keys, first to last hit; the second is ours, first hit to death, for
  killed creatures only, over keys and builds of different levels. The two are not the same measure.
- `late-effigies.txt` (`late.py`): effigies without a hit or an order for 10 s after they entered combat.
- `unit-tests.txt`: `BotTargetOrders.cpp` and `BotStandOpener.cpp` linked to the built game library with the small stand-in for Catch2. The full suite was not run.

The archives keep neither the reach list the planner saw nor the walk, so which member would have been given a withheld order is not replayed.

Raw and work files: `/home/accoleon/wowmidnight-runtime/evidence/i1903mp/work/` (`build1.log`, `build2.log`, `build3.log`, `up.log`, `miss.tsv`, `silent-new.txt`).
The archives are those of `/home/accoleon/wowmidnight-runtime/evidence/` `i1903kp`, `i1903ky`, `i1903lg`, `i1903lz`, `i1903la`, `i1903lw/bots-events-final.sqlite`,
`i1903mn/work/mj2/bots-events.sqlite` and `i1903ea/party-run-1.sqlite`.
