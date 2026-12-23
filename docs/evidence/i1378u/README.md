# i1378u: Prey: Venom Ambush world quests and isle kills

Stages: `venomambush-1378.stage` (95942, 96588, 96591, one isle hunt), `venomambush2-1378.stage` (96589, 96590),
`hunts-1378.stage` (four Hard hunts), `huntrock-1378.stage` (91226 at the moved crystal point). Check: `venomambush.check`.

## Sources

| what | source |
|---|---|
| objectives, weights, creatures per zone | quest objectives in the world database |
| spawn points | corner points of the client's QuestPOIBlob hulls; most lie within 0.5 yd of the ground |
| 34 gold 16 silver, Astalor's two lines, the ambusher's three lines, 2 % per Fresh Blood, 10 % per ambusher | videos of "Warcraft Quest Guide" (ids ywlX1Tc-YP4, uypXCXHjUj4, 5Yv983N0LA8, zJsg-hc9PSc) |
| Imbuing 1288903, Anguish Grenade 1288881/1288878 | client spell data |
| a kill can leave a Minor Coalescing Anguish whose creature gives progress | warcraft.wiki.gg/wiki/Coalescing_Anguish, through an earlier research run; the page itself was not opened here (it refuses the request) |

Estimates: area radius of 96588, 96590 and 96591; the nets' places in 96591; respawn 60 s; the ambushers' wander distance;
the nets' health; Fresh Blood's despawn after a click; the Venom Shroud aura; 15 % per isle kill for a Coalescing Anguish.

## What the sources do not support

- Progress for the kill itself: the guide lists world quests, treasures, rares, Remnants, traps, ambushes and Ripostes. In the
  isle parts of the Kursak and Edgath videos that were viewed (1 to 2 frames a second) no "+Hunt Progress" shows at an
  ordinary kill.
- Lines of the ambushers 268756 to 268759: the Janoa, Kursak, Batani and Kadani videos show only "Ambushed!" at the ambushes
  found; the target speaks in the final fight. No line was added.

## Results

All five world quests were finished and turned in by a questing bot. The bots filled the bar with ambushers and nets only; no bot
clicked Fresh Blood, so its click, the grenade and its 2 % are not tested.

| Hard hunt | zone | seconds, table to turn-in | seconds travelling |
|---|---|---|---|
| 91240 Hunteve, hunter | Coiled Isle | 449 | 176 |
| 91240 Hisle, paladin | Coiled Isle | 363 | 175 |
| 91226 Hrock, druid, moved crystal point | Coiled Isle | 396 | 165 |
| 91234 Hwar, warrior | Zul'Aman | 388 | 160 |
| 91242 Hlok, warlock | Voidstorm | 522 | 112 |

A 91226 hunt at the old crystal point (Hdru) stood 7 minutes on a rock without progress; it went on once it was teleported 19 yd
north, so its time is not counted. One kill on the isle left a Coalescing Anguish (Hunteve, +7).
