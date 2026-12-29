# Bots that stood still at the end of a stalled walk

`stranded.stage` stages two bots at each of two places where live bots stopped with `hop_failed`: the Ohn'ahran coast
(map 2444, on the way to the barrow goal of 38145 on map 1220) and a ledge inside the Path of Huln (map 1220, on the way
to the turn-in of 40219). Read `trip_open`, `watchdog`, `island_recovery`, `hop_done` and `failed` in the slice's event database.

| place | before | with the changes |
|---|---|---|
| coast, step marked `notravel` | no flight is tried on the first leg, `hop_failed` after 45 s | the leg is flown in 81 s, both bots reach Val'sharah |
| ledge, destination planned in Val'sharah | `stranded:false` at 45 s, `hop_failed` | `stranded:true` at 45 s, taken to the flight master |
| ledge, destination planned in Highmountain | 3072 yd way out | 193 yd way, both bots walk off the ledge |

The bots wear item level 1 gear: they die to the creatures of both places, so the runs do not show the quests turned in.
