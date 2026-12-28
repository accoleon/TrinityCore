# Trials of the Shul'ka (90824 - 90834): the chain is played without a controller credit

Bots: Kalvin and two copies of its stage file, Fury warriors of level 87. `run_id` is the server run in `bots-events.sqlite`.

| quest | run | bot | result |
|---|---|---|---|
| 90832 | 8, 9 | Kalvin | accepted to turned in twice, the second time inside the chain; 15 throws, 15 kills, label 5102 |
| 90832 | 8 | Kalvinb, beside Kalvina | both rituals ran at once at the same place, each bot counted only its own kills; Kalvinb turned in |
| 90832 | 8 | Kalvina | logged out after 6 kills: the ritual ended without credit; the bot did not go back to the option |
| 90827 | 8, 9 | Kalvinb, Kalvin | 8 of 8 parts looted and turned in; nothing was changed for it |
| 90824, 90826, 90829, 90830, 90831 | 9 | Kalvin | accepted and turned in by its own play |
| 90833 | 9 | Kalvin | stopped: the option gave its credit and started no fight |
| 90833, 90834 | 10 | Kalvin | after the option sends Morta'ka at the player: killed and turned in |

Runs 9 and 10 are two server runs: the restart between them applied the 90833 change.
`controller-credits-by-run.txt`: the quest problems (`mechanic_skip` for 90833 only in runs 3 and 8, before its rows existed) and the
interactions by kind. Runs 9 and 10 hold no `mechanic_skip` and no `spawnless_objective`.

## Sources and estimates of 90832

- Client spells: 1237351 (credit 244456, vehicle 245189, En'liahn 245251, fifteen summons in order, eight and seven), 1237583 / 1237587
  (the throw), 1237626 (label 5102). Reference data: creature health. Zygor, RestedXP: the wards' points, the enemies to the north.
- Estimates: vehicle id 9192, the places of the vehicle and of the manifestations, the 3 s between two of them, the second half after
  the eighth death, their damage modifier 0.1 and content tuning 4283, that En'liahn's death ends the attempt.

## Not run

- No client played the quests. The death of the player or of En'liahn, and leaving the vehicle by its button, were not played.
- The Aln'haran Tears (244441) of 90831 have no spawn: the quest is completed by kills alone.
