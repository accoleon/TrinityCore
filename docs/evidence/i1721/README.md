# The Venomous Abyss raid finder wings: zone-in to the first boss pull

Retail from Warcraft Logs raid finder reports (zone 53, difficulty 17) of each wing; ours from the slice's
`bots-events.sqlite` read by `scripts/walk.py <sqlite> <lfg> <instance> <boss>` (landing, pull time, the
puller's 10 s trail, trash kills, stalls: out of combat, moved under 3 yd for 10 s or more).

## Retail (Warcraft Logs)

- `wcl/segments.txt`, `wcl/segs.json`: per wing, the reports' first-boss pulls and the trash fights before them.
- `wcl/trash-positions.txt`, `wcl/trashpos.json`: the trash NPCs of those fights and their positions.
- `wcl/firstpos.json`: the players' positions at their first events (the zone-in).
- WCL x/y map to game coordinates as `gameX = wclY / 100`, `gameY = -wclX / 100`.
- Report start is not the zone-in (players are about 250 yd in by 18 s; the map allows no mounts), so the
  retail time is median(pull - first trash) plus the walk from the zone-in to the first trash at 7 yd/s.

| wing | retail zone-in | retail trash before the first boss | retail time | 1.5x |
|---|---|---|---|---|
| 3316 The Soulcoilers | (-39, 0) (entrance areatrigger destination, world_safe_locs 200074: (-45, 0)) | entry corridor: Juggernauts (63, +-4), Seers and Assassins (113-117), pack (138-164), side pack (101-108, 26-35), Serpent Wards | ~99 s | ~149 s |
| 3317 The Essence of Venom | (470.23, 0.12) | Vile Crypt and Venomducts: Juggernauts + Acolyte (678-686, -120..-128), Assassins, Noxiss (718, -183), Infuser (708, -145), Assassins (722-727, -228..-235), Juggernauts + Acolyte (757-766, -256..-260). No Pit of Fangs, Gorefang or Hatchlings of Vexhul | ~176 s | ~264 s |
| 3318 The Serpent Warren | (470.23, 0.12) | Crypt of the Soulcoilers: Revenants, Vigilant Protectors, Swarming Hatchlings (662-737, 177-311) | ~317 s | ~475 s |
| 3319 The Tomb of Ula'tek | (802.07, 0) | Juggernauts, Writhing Behemoths, Infuser, Acolyte (855-937, +-15), then Venomweaver Vexhiss (977, 1.6) | ~187 s | ~280 s |

## Ours (slice, after the fix)

| wing | roster | landing | trash fought | zone-in to pull | stalls > 10 s | file |
|---|---|---|---|---|---|---|
| 3316 | vf | (-45.00, 0.00, 557.83) | corridor: 2 Juggernauts, 2 Seers + 4 Assassins, 3 Juggernauts | 110.4 s | 0 | `runs/3316-vf.txt` |
| 3317 | vg | (470.23, 0.12, 510.41) | Vile Crypt and Venomducts: Juggernauts, Assassins, Acolytes, Infusers, Noxiss Venomcrest, Seer, Corrosive Venom | 254.5 s (pull of Breath of Ula'tek, 258557) | 0 | `runs/3317-vg.txt`, `runs/wing-3317-check.txt` |
| 3318 | vc | (470.23, 0.12, 510.41) | Crypt: Revenants, Oracles, Defenders, Vigilant Protectors | 228.4 s | 0 | `runs/3318-vc.txt` |
| 3319 | ve | (802.07, 0.05, 476.85) | 2 Behemoths, 2 Acolytes, 4 Juggernauts, Vexhiss | 158.9 s / 178.5 s (two instances) | 0 / 0 | `runs/3319-ve-instance2.txt`, `runs/3319-ve-instance3.txt` |

`runs/3317-vb.txt` is the 3317 run before the walk escape change (258.2 s, a 26 s stand at (750, -308) where
the steering rays refused the descent into the Entombed Sentinels room).

Every other wing's trash in an instance is despawned at creation (`Server.log`: "trash ... despawned, it stands
in raid finder wing N and this instance is raid finder wing M"); `wing-3317.check` reads it for wing 3317.

## Rosters

`wing-<s>.stage` (goal raiding), `rest-<s>.stage` (goal none, staged first so the healers start the queue
rested), `release-<s>.stage` (goal none, so the roster does not queue again).
