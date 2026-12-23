# i1903pc: members killed by one blow on trash (Den of Nalorakk)

Offline: read from recorded keys, no party was run. The replays use the member's recorded positions and a straight way.

| file | what |
|---|---|
| `deaths-all.txt` | the member deaths outside the boss encounters: the killing blow, its share of the maximum health, the health before |
| `deaths-one-blow.txt` | the 42 whose killing blow took over half of the maximum health: cast start to hit, the member's last three seconds |
| `hits-over-half.txt` | every ability that took over half of a member's health at once, hits and sizes |
| `spear-hits.txt` | each Poison Spear Volley hit with the member's hazard and movement rows |
| `spear-replay.txt` | `BotHazard::WaitsForStrike` and `ChargeMeetsStrike` over the recorded spear hits |
| `unkicked-casts.txt` | heavy cast-bar hits: how the timeline had them, and whether the kick plan had found no kicker |
| `readers/` | the scripts |

Poison Spear Volley: in 30 retail keys the spears strike 0.99-1.06 s after the cast ends, on the server 0.51 s. Size, circles per cast and
damage agree with the logs.
