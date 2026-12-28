# The tank's way in a gather, Den of Nalorakk

Read from the recorded events of set zbl (run 3) and the tank tracks of the four logged keys. No server run has measured the changes.

| cause | where seen | change |
|---|---|---|
| a creature 44-53 degrees off the way on is walked up to and the walk to it is walked back (`DrawnBeside`) | first gather of log-27700909, spawn 11000510: about 25-30 yd, 4-5 s; the logged tank strikes it from 40 yd. Snow field, spawn 12195051: about 10 yd | `BESIDE_TURN_DEG` 60 to 40 |
| Wild Charge back to a drawn creature when a healer or trail wait begins (`PullGatherPhase` is 2 in a wait) | valley chain 17200: 24 yd back, about 6 s; chains 17200 and 17270 of a second key | the gate asks `DrawsGather` |
| the way leads round a pack that a later leg draws | first gather, leg to 12197020 round 11000504: 86 yd for 54 straight, about 10 s | that pack is drawn first (`LaterLegOnLine`) |
| a Brewmaster whose Provoke is away walks into the pack and out again | leg end at (4318,-5106), 30 yd back | the gather's strike draws from its own range |
| the tank turns back to a trailing pack for a small gain and stands up to 30 yd from the marked place (`MeetSpots`) | 39 `meets` rows | a yard off the place counts 0.1 s, in the condition too |
| the tank ends the carried pack's walk 8 yd short of the stand | Nalorakk's pack: stand at (4993,-4830), mark at (4999.5,-4826) | a keystone's carry gather walks to 2 yd |

What keeps a pack open:

- Valley, 64 and 100 s: 8 of 8 drawn creatures are near within 5-15 s. The capacity choice cuts the gather to 8 of 17 (`spare_why` cut); the rest is a
  second draw. No change to the walk shortens it.
- Nalorakk's pack: two Bonded Beasttamers (245145) cast Shoot (1246847) back to back from about 30 yd and come no nearer than its range. The logged tank runs
  on to (5017,-4816) and fights at about (5011,-4834). The mark's place decides this; the report proposes the guide lines.

Left as they are: healer waits (45, 1.7 s on average), trail waits (18, 3.1 s), `FetchesCaster` at a creature that does not cast (up to 2.5 s, 2 of 9).
