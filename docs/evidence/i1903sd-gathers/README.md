# Den of Nalorakk, the gathers after the first: patrols that join, Razor Dive, stands without a reason

Sixteen parties in one wave on `05fdaaa8aa44`, played to their windows: six of `blood` at +21 from the entrance, four of 23320902 and two of
24460440 at +20 from their second gather, two of 24460440 and two of 23351536 at +20 after The Hoardmonger. The commit `38abb09217e` after the
wave (the step aside in every wait, more named reasons) was built, booted and unit tested; no wave ran on it.

## Cause of the deaths in the stored keys

Patrol Spirit of Hunger 11000565 joined while the gather's own Spirit 11000625 lived in 4 of the stored keys, and all four had deaths
(`tables/join-stored-keys.txt`, `tables/spirits-stored-keys.txt`). No stored log fights 11000565 in this gather. It was woken by a worn proc's
strike (Venomfang Burst, Void Eruption, Rampant Thorn), by an Arcane Orb it walked into, by a 101 yd way round for a 55 yd leg that led the pack
back across its walk, and by a tank that stood on its walk while it waited for its party. The logs' procs wake creatures too, so the spells stay.

Ruled out: how full the cooldowns are as the second gather begins (`tables/cooldowns-ready.txt`: the logs and our keys both have about half of them
ready); Razor Dive's damage, ticks and number, Feast of Misery's damage a hit. Razor Dive on a member that bleeds already: 1 of 206 in the logs, 14 of
978 in our keys, 0 in the wave.

## The wave against the check

| check | result |
|---|---|
| no wipe | fails: keys 11 and 12 (24460440, second gather) |
| no death in 14 of 16 | fails: 12 of 16 |
| no creature outside the pull joins `blood` | 6 of 6 up to second 560 |
| the second gather's Spirit, seconds | `blood` 45 to 65 (log 51, at +24); 23320902 62 to 76 (log 49): over 1.25 times |
| damage taken a party, second gather | 23320902 25 to 37 million (log 29); `blood` 13 to 18 (log 22, at +24) (`tables/taken-second-gather.txt`) |
| no stand over 10 s without a logged reason | two with `stand_reason` none (key 6, 13.2 s; key 8, 11.7 s); their rows are `avoid.hazard walk_hold` and `way.round hold` |

Not measured: each member's share of the damage by role, all five players' casts round each ability, the gathers after The Hoardmonger against the logs.

## Deaths inside the windows (`tables/deaths-in-the-windows.txt`, `tables/wave.txt`)

- Key 11, 24460440: 38.6 Arcane, 42.6 Holy Paladin, 47.0 Arcane, 58.8 Demonology, 73.8 Brewmaster, 77.7 Subtlety. The tank's Roll at 13.7 s took it
  toward Spirit 11000593, which joined at 14.4 s; the members were held behind the Yearlings of 11000567 and came late, past more creatures.
- Key 12, 24460440: 84.4 Demonology, then a wipe from 359.7 to 429.4 s. The four members stood at (4285, -5157), held by the pack of 11000551, while the
  tank gathered 150 yd ahead.
- Key 13, 24460440: 356.8 Demonology, two Glacial Revenants and an Avatar of Determination, nothing ready.
- Key 15, 23351536: 242.3 Arcane, Avatar of Determination 1240280 for 1.1 million at 78 percent health.

Readers in `readers/`, raw files in `RAW-WINDOWS.md`.
