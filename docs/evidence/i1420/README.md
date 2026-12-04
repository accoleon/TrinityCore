# Future of the Flights 65998 at step_order 189 (Intro & The Waking Shores)

`events.txt`: rows of the slice's `logs/worldserver/bots-events.sqlite` for Eggpal (staged on the guide point
(4133,156)) and Ledgepal (staged at (4121,137,37)).

- Baseline (build 79888a6406, ids 2598..4431): Ledgepal kills all 10 Infused Ruby Whelplings with no credit (the
  whelpling objective 427478 is SEQUENCED after 191884, which nothing credits); Eggpal then walks to spawn
  99029850 (4120,111,42) and stops `hop_failed ... made no progress for 45 s (28 yd left, path)` (id 4431).
- Fix (ids > 10472): 191884 credited on line of sight (10484, 10589), whelpling kills count, Ledgepal reaches
  427478 9/9 (13398), step 326 done (13401) and opens steps 328/332/333. Eggpal 5/9 and then held on a closed
  navmesh island at (4122,121,37) (steer.floor_exit refused, closed_island true).
