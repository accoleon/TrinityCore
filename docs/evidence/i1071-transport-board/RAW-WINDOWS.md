# i1071 transport boarding - raw windows

| file | md5 | what |
|---|---|---|
| stacks/evidence-archive-2026-11-17/docs/evidence/i1071-transport-board/bots-events.sqlite | 5baea58432da649cd75ae413c1ebecf8 | slice-i1071 bot event log (bot Jayson guid 18); run 1 events 4469-4680, run 2 events 7726-8413 |
| stacks/evidence-archive-2026-11-17/docs/evidence/i1071-transport-board/jayson-transport-rows.txt | 0ca8302aef6d1e9b906f5e5aec0a51d8 | Travel.transport.* (no aim), Guide.step.open, quest staged/turned_in/accepted/failed rows of Jayson from event 4469 |

Read: `sqlite3 -readonly <file> "SELECT id,subsystem,feature,type,payload FROM event WHERE guid=18 AND feature='transport'"`.
