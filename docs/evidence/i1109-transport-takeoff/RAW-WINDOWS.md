# i1109 transport take-off - raw windows

Archive: `stacks/evidence-archive-2026-11-21/docs/evidence/i1109-transport-takeoff/` (relative to the root repo).

| file | md5 | lines | bytes | what |
|---|---|---|---|---|
| bots-events.sqlite | edad8f3597c6029a775adbed562221bc | - | 2641920 | slice i1109 bot event log (`.backup` of the live file); Jayson guid 18. run_id 2 = binary c13caf2de3 (changes 1-3), run_id 3 = binary aa47c9ee05 (+ take-off past the model box) |
| wth-replies.log | e385daae7b7be63459710dbcbcddf294 | 47 | 6864 | every `WTH reply` line of the slice's Server.log files (req 1-47; item-4 samples are req 15-23, 30-37, 40-47) |
| Opcode.log | fa1dabbcd536d816314ae044cfc9669b | 1580 | - | the client session's opcode trace (account 1, Mabel); attach excerpt in attach-opcodes.txt |
| i1109-samples-prefix.txt | 85929cd3e99edc306404c0c5f02c10fa | 48 | 2498 | item-4 sample set 1 (invalid: the bot relogged on 13386 not_takeable, then flew off) |
| i1109-samples-pre.txt | e3d7d042c1b1f92e0c6faaeb3ea1673a | 40 | 3649 | item-4 sample set 2 (boarded at Thassarian; the bot walked the deck 1 s after the attach) |
| i1109-samples-pre2.txt | 2e3f15c512d3b321448858265afddeff | 40 | 3659 | item-4 sample set 3 (boarded at Chief Engineer Boltwrench, `.bots rest` hold) - the table in EVIDENCE.md |

Read: `sqlite3 -readonly <file> "SELECT id, subsystem||'.'||feature||'.'||type, payload FROM event WHERE guid=18 AND feature='transport' AND type IN ('left','adopted','boarded')"`.
