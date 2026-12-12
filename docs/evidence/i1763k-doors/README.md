# The Soulcoilers doors (raid finder 3316, map 3004)

- Model: display 127159, FileDataID 8014771 `world/expansion11/doodads/dungeon/12du_ulatek_dungeon_door05.m2`
  (listfile), the raid's own door folder; its door sounds are `go_12du_ulatek_dungeon_door05_oneshot_*`. A
  two-leaf serpent door (fangs, horns, a venom orb and drip), 22 x 22 yd, that fills both arches. Compared in the
  client against 127061 (`12du_ulatek_dungeon_door03`, a plain two-leaf door) and 127060 (an unnamed 34 x 51 yd door
  beside it in the listfile, taller than the arch). Retail's serpent door shows red eye and tongue details where this
  model shows a green venom orb.
- Positions: the narrow part of each arch from the navmesh (`navmesh-width.py`): entrance x 71..77 (walkable
  y -7.5..7.5, floor 553.4), north gate x 259..270 (floor 522.4); the doors stand at x 74 and x 265, y 0,
  orientation 0, and the client stops a walking GM at x 72.2 and x 263.2 (`gm-walk-gps.txt`).
- Triggers: the gate is DoorData OpenWhenDone on Nek'zali; the arch opens when the second Venomfang Juggernaut of
  the entrance pack (spawns 99401728, 99401729) dies, saved as `EntranceDoorOpen` in the lock data.
- Runs: three raid finder kills (`encounters.txt`, `encounter-N-ref.txt`); `bot-gate-passage.txt` counts bot
  positions at the gate from 3 min before each pull to the kill (0 in every run) and the bots past it after.
- Stills: `RAW-WINDOWS.md`.
