# i1903ju: Nalorakk (encounter 3209) at +24, the Onslaught's lane and world standstills (item 1903)

Base slice/i1903jt 8d2654a5d57. Everything here is read from the archive of i1903jc (`RAW-WINDOWS.md`). **No wave was run on this build.**

## Lane of the throw

- Kills (`kmap.txt` from +19, `walks.txt` from +14): the Echoes lie behind and beside him seen from his tank. At the mark the tank is within 3 yd, along the line of the throw, of where he stands at the next
  Onslaught (medians), so he is led on between a Maul and the Onslaught. Ours: 6 to 9 yd, the tank's ordinary distance, so he is not led.
- Ours, wave 13: 96 of 181 drops lie in the tank's half at the next Onslaught (kills 46 of 184). Two causes of similar size (`drops.py`): 57 were dropped on the side the guide's way
  leads to, and 39 were dropped behind that side but the tank then stood elsewhere (27 of them more than 40 degrees off it).
- With the same drops (`shift.txt`, waves 11 to 13, first 300 s, 159 Onslaughts with nine Echoes): an Echo within 4.5 yd of the lane 40 as played; 27 had the tank only turned,
  0 had it led him 5 yd as well; median 6.1, 8.2 and 11.6 yd. This is geometry, not a played result: it leaves out the time the way takes and how he follows.
- Change: `BotAI::UpdateTankCoverStand` picks his place (0, 4 or 8 yd on) and the bearing with the widest lane, drops still carried included; bearers drop behind that bearing.

## The mark at 75 s of party jq

The server stood still: no event of the Outlaw between 69.78 and 74.46 s, and no Server.log line of any instance between 449013 and 453123 ms, so the whole mark fell in one world update.
No rotation row could fire, and none is changed. `stalls.txt`: wave 13 has 12 gaps of 1 s or more during pulls, and 13 of its 37 deaths fall within 1 s after one (wave 12: 7 of 36,
wave 9: 0 of 27). A death after a gap is not thereby shown to be caused by it. In waves 12 and 13 many gaps are 60 s apart (1797951904, 1964, 2024, 2084, 2145, 2205; 1797953102, 3162, 3222,
3282). What runs then is not established.

## Forceful Slam on the Feral of party jq

53 s: it left the circle at 49.3 s, walked 11 yd, and the circle was seen again at 53.02 s, 0.27 s before the hit. What took it back in is not established.
