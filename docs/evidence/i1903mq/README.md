# The dealers' focus between a Spirit of Hunger and its Starvation Effigies

Code work: no party ran on the corrections. Before: archives of Den of Nalorakk keys on older builds, `mj` run 3 (4e9c0cc22f70), `ky` run 5 (0849accb432f), `kp` runs 3 to 7
(bc0dd7e8267a, 831639ee0c62, dd89021a74c4, 21ae53791a0d, c34e92e0657f). Base of the branch: 1fd38456b6e. The planner's sizing of an effigy is the same in all of them.

| file | what it holds | reader |
|---|---|---|
| `turns.txt` | what each order gave way to, how long it was held, whether the dealer came back within 8 s | `turns.py` |
| `flips.txt` | turns between the Spirit and a living effigy, by how many dealers turned in the same plan | `flips.py` |
| `returns.txt` | the base plan's returns from a living effigy by the rule that made them, from the replay | `replay/` with a print added |
| `turn-cost.txt` | casts and damage in the 2 s after a turn against the dealer's mean | `cost.py` |
| `spread-logs.txt` | 14 logs of +18 to +25: the creature each single-target cast names, visits to an effigy, changes of target | `refspread.py` (network not needed; `uv run --with click`) |
| `spread-ours.txt` | the same shares of ours | `ourspread.py` |
| `guards.txt` | how guard and escort orders end | `guardend.py` |
| `chain-assist.txt` | the chained gather's assist: how long an attack is held, and the drops with the 500 ms | `drops.py`, `keep.py` |
| `replay.txt` | the plan before and after over the recorded half seconds, and one effigy's life in a closed loop | `feed.py`, `replay/replay.cpp`, `sim.cpp` |
| `unit-tests.txt` | four test files against the small stand-in for Catch2, not the full suite | `replay/ut.sh` |

Limits:

- The replay keeps the recorded health: it shows orders, not results. The dealer's rate and the pack's loss are rebuilt from the damage rows, every creature counts as in reach, guards and escorts are left out,
  and the priority enemy is always the Spirit. It gives more turns than the archives hold (176 against 93 from a living effigy in `mj`).
- `turn-cost.txt` finds no loss in casts after a turn and in two of the three archives more damage. The case for holding is the effigy's life, not the dealer's casts.
- The spread of the logs counts casts; the visit lengths are from the first to the last cast that names the effigy.
- What fails the assist's test from tick to tick is not recorded in the old archives; the drop's reason names it from this branch on.
- `keep.py` matches a creature by its entry, the row has no guid.

The unpacked copies are removed; unpack the archives again before running a reader. Raw and work files (`RAW-WINDOWS.md`): `/home/accoleon/wowmidnight-runtime/evidence/i1903mq/work/` (`build1.log`, `rep/` with the feeds). The readers ran on unpacked copies of
`i1903mj/bots-events.sqlite.zst`, `i1903ky/raw/bots-events.sqlite.zst` and `i1903kp/bots-events-i1903kp.sqlite.zst` in `/home/accoleon/wowmidnight-runtime/evidence/`.
