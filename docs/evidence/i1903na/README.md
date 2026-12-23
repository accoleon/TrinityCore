# Creatures that join a fight outside their pack, Den of Nalorakk (item 1903)

Source: the eight full keys of `docs/evidence/i1903mj` (run_id 3, build 4e9c0cc22f7). No new key was run; the build of this branch compiled and booted.

## Joins by cause (`joins.txt`: every join with a spawn row; summons left out)

| cause | keys and seconds into the key | cost |
|---|---|---|
| a member walks into patrol 11000565 behind the gather | ab 213 | 164 s, 5 deaths in the wipe that follows |
| the puller's gate errand to 11000498, 3.9 yd from Spirit 11000593 | bb 544, bc 681, cb 370 | 66, 74, 45 s |
| the puller's planned walk passes too near (corner cut) | aa 234 (16.2 yd), ab 130 (15.7 yd), both 11000593 | 84, 48 s |
| the puller meets patrol 11000565 | bc 554, cb 209 (15 yd each) | 70, 83 s |
| Void Eruption 1310209 round the struck target, by a dealer | aa 232, ac 272 (Spirit 11000565, 21 and 48 yd from the caster) | 60, 65 s |
| the same proc, by the tank | aa 133, bb 324 (11000594), bc 423 (11000601), ba 474 (pack 551/557/567) | 48 to 82 s |
| a dealer's area damage on the neighbour pack | bb 2421 (Mystic 11000460 and beasts) | 50 to 73 s, 1 death |
| the puller chases in an old fight after its plan ended | ba 473 (11000593, 14 yd) | 71 s |
| not found | ac 395 (11000593; nobody seen under 16.5 yd) | 29 s |

`joins.txt` counts every party death until the creature is dead, not only its own. In ab the killing blows of 252, 278 and 303 s are Spirit 11000625's,
which was in the pull, and one of 303 s is 11000565's.

## Retail

`readers/first_hits_all.py` over the cached Warcraft Logs fights: 1310209, 1310088 and 1306639 are a creature's first event of the log, with no other
creature opened in the 8 s before, 126 times (`retail-first-hits.txt`). DB2 gives them a radius round the struck target (10, 6, 8 yd) and no
attribute for enemies in combat. The core is right; the bots avoid it. The cached logs are parts of fights, so a missing earlier event is possible.

## Replays

- `picks.txt`: 356 gate choices; two change, both away from 11000498 (bc 537 s to 11000458, cb 360 s to 11000479). In bb 544 s no other spawn was left near.
- `corner.txt`: ab 130 s, the planned line passes at 19.1 yd; turning 3 yd before the corner brings it to 16.3 yd, 1 yd before it to 18.2 yd. The puller was
  at 15.7 yd, so 0.6 yd is the pathfinder's.
- The hold for the proc and the wait behind a patrol are covered by unit cases only: the archive has no track of the patrol between its rows.
- `unit-tests.txt`: the cases of the four changed test files on a stand-in for Catch2's macros (30 of the 32 gate cases; two need server headers).
