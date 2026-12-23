# Room for traps at the crystal points of the Prey hunts

`.prey points [zone]` runs the hunt's placement test (`PreyHuntMgr::TryPlace`) 100 times from every distinct crystal
point; `.prey point` runs it from any place. They need a character on each hunt map.

- `points-before.txt` / `.tsv`: 128 points; three have no room at all (0 of 100): 91121 in Harandar, whose height was 12 yd under
  the client's pin (at the pin 31 of 100), and the shared Hard and Nightmare points of Voidstorm.
- The points are the client's own map pins (`quest_poi_points`) and stay. The server tries once a second, so a point that
  passes 6 of 100 still gets a trap about every 17 s; where nothing fits, the bot hunts on the nearest ground with room.
- `preypoints-1378.stage`: the four characters of the audit.
- `room-1378.stage`, `harandar-1378.stage`: whole hunts from the Hunt Table at the cramped points and at the restored ones.

Harandar at the restored points: 91121 finished by two hunters, 91109 by two, 91111 by one, no fight lost. The sixth hunter
took the Nightmare hunt 95024 of Eversong Woods instead and finished it.
