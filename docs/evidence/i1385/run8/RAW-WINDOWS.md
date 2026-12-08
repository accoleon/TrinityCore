# Raw windows, item 1385 run 8

Slice i1385f Server.log per attempt, archived under `stacks/evidence-archive-2026-12-08/docs/evidence/i1385/run8/`.

| file | md5 | attempt | code | outcome |
|---|---|---|---|---|
| Server.attempt1.log | dbffb078dfa3af23da702c94d9582aee | 1 | 181af44af6 | The Coiled Altar killed in 682 s (5410 casts on Zul'jan held at 1 health); Ula'tek knocked its tank into the arena and regenerated, not killed |
| Server.attempt2.log | 55ec06d321823f8e304a40d946d7711f | 2 | 589a3b5fb2 | The Coiled Altar 366.5 s, Ula'tek 436.5 s |
| Server.attempt3.log | 2a4215e6dedf2ad2383bfaf8b63a62ff | 3 | 589a3b5fb2 | The Coiled Altar 365.7 s, Ula'tek 447.1 s |
| Server.attempt4.log | 9134e1f634b2983209a11da63562a618 | 4 | 589a3b5fb2 | no pull: the tank took the altar's west link back (attempt4-tank-route.txt) |
| Server.attempt5.log | b901a545c24cc73721df3f800db64b30 | 5 | f2cdac1007 | The Coiled Altar 369.8 s, Ula'tek 437.6 s |
| Server.attempt6.log | 1f79dcc708eb88b5e27da0cbaee53b15 | 6 | f2cdac1007 | The Coiled Altar 502 s, Ula'tek 442 s |
| Server.attempt7.log | f6145be444780eb13d3bdc08954f70cd | 7 | f2cdac1007 | The Coiled Altar 356 s, Ula'tek 497 s |

Attempt 8 (f2cdac1007) was cut off mid-fight by the wrap-up; its log is not archived and it is not counted.

Bot events: `stacks/active/i1385f/logs/worldserver/bots-events.sqlite` (attempt boot epochs in
`stacks/active/i1385f/attempt<N>.boot`, end stamps in `attempt<N>.end`). Pull ids of `tools/telemetry/telemetry i1385f
encounters` map to attempts as: 1, 2 attempt 1; 3, 4 attempt 2; 5, 6 attempt 3; 7, 8 attempt 5; 9, 10 attempt 6;
11, 12 attempt 7.
