# Den of Nalorakk: what holds the tank in a gather

Offline reading of set i1903zbj (14 keys: Guardian c g k on route log-27700909, d h l on log-27915621; Blood a e i m; Brewmaster b f j n)
beside the logs' tank casts and places (`mplus-ref replay`). The code change of this slice is neither compiled nor played.

## Guardian, first gather, key c (seconds of the key's timer)

| s | our tank | order | logged tank, 27700909 |
|---|---|---|---|
| 8.5-10.6 | Travel Form, then Bear Form | walk to leg 0 | Travel Form 8.5, Bear Form 10.6, on the ridge |
| 10.7-15.2 | Moonfire each global cooldown at the two Gatherers drawn already; walks at run speed to (4309,-4990) and on | leg 2 (11000510) open, in Moonfire's range from 12.4 | (4312,-5000): Moonfire at 11000510 14.4, at 11000513 15.5 |
| 15.4 | in the valley (4278,-5001), z 88: 11000510 and 11000513 notice it | leg 2 landed | on the ridge (4303,-5002) |
| 16.7-17.4 | stands for the Gatherer's strike | hazard, 0.75 s | goes on to (4291,-5021) |
| 17.4-22.1 | climbs back, z 91 to 105, at 3 to 5 yd/s; no chase: point moves | leg 3, planned again at 19.9 as the drawn creatures stand in the way | draws 11000506's pack 18.4, 11000508 20.6 |
| 22.1 | Moonfire at 11000508 | leg 3 | 11000520 23.2, 12197020 25.4, Spirit of Hunger 26.3 |

Keys g and k run the same way. In d, h and l the first Moonfire (10.6-10.8 s, 40 yd) is refused with cast result 92 (not in this shapeshift
form): the tank is in Travel Form until 35 yd from the creature, its strike reaches 40. The retry a second later comes 15 yd farther on.

## All gathers

Seconds from the moment the leg's creature is within the strike's range to its joining the fight, legs without an ordered wait:

    (104, False) legs 183 median lag 1.5 over 1.5 s: 91 sum 335 s
       late draws with a global-cooldown spell verified meanwhile: 59 of 91 casts 131 seconds 176
    (250, False) legs 103 median lag 1.7 over 1.5 s: 53 sum 249 s
       late draws with a global-cooldown spell verified meanwhile: 25 of 53 casts 119 seconds 161

One Blood leg of 101 s is in the last line. Sight is not in these numbers: a creature in range may have been out of it.

## Brewmaster

Provoke refused with cast result 215 (it cannot be done right now): 70 of the set's draw rows; the cases read, keys b and f, are during a
Roll. It is pressed at 31 yd, one yard before the draw;
key f 16.6 s: 30.0 yd to 11.4 yd, seven refusals, drawn 0.8 s late among the creatures.

Aflame, by where Fiery Shrapnel lit the ground: the gather's walk has too few ignitions to explain the ratio.

    gather ignitions 57 struck each 4.6 aflame hits each 16.6 damage each 48614 sum 2771002
    stand ignitions 879 struck each 4.9 aflame hits each 21.2 damage each 65394 sum 57481110

## No fault of the walk

- Blood's second and third gather (39.7 s, 31.0 s): `tank-gather` counts until the tank is within 10 yd of the phase's place (4132.6,-5124.1);
  ours fights at (4129..4141,-5131..-5139). By the chain rows, key a: first blow 116.4, stand 123.3, 6.9 s; the log 7.2 s.
- The worst 15 far pulls of `leaves`: in 6 the creatures left are Sentinel of Winter and its Raging Squalls, in 8 the pack stays with the
  tank or catches up (4 or more within 12 yd three to six seconds later). In key j at 300 s the pack stays behind (59 yd after 14 s).
- Travel Form: 3 to 12 times a key (aura 165961). Stampeding Roar: 9 to 12 times.
- Stands of 13.6 and 20.5 s before the valley's first draw (keys g, k): the healer drinks, `healer_hold` at `draw`.
