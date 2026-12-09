# Item 1643 raw windows

Archived under `stacks/evidence-archive-2026-12-08/docs/evidence/i1643/` (paths relative to the root repo). One boot of
slice i1643 at 705a2c0474: raid finder wing 3316 (The Soulcoilers) formed by the finder around the client character
Andra (`.bots self on Andra`, queued from the client with `JoinSingleLFG(3,3316)`); Nek'zali killed in 308.3 s
(0 deaths), The Twin Fangs killed in 664.2 s (10 deaths; Marden, Kalvin and Andra by `.die`, `.bots self off Andra`
right after).

| file | md5 | what |
|---|---|---|
| `Server.i1643.log` | 26d258b06fe643cc52f8db68d17ded37 | the boot's Server.log (encounter open/close lines, the RepopAtGraveyard line, WTH reply req=11) |
| `GM.i1643.log` | 238bda096942ce1eadaab59da8c0c3c8 | the three `.die` commands (03:49:22-03:49:25 UTC) |
| `bots-events.i1643.sqlite` | 4a1ee6b835410a6b3fc627be22fb4af1 | the slice's bot events (`fight-revives.sql`, `after-kill-revives.sql` read it) |
| `20261208-194929-tf-dead.png` | 8f7b448931eb40f94d93de9dd18a47c7 | Andra dead during The Twin Fangs: popup "A member of your group is in combat.", Release Spirit greyed |
| `20261208-194948-tf-dead-15s.png` | ee8f66e33a9a4606eacbce1ea4f8a443 | the same 19 s after the death |
| `20261208-200024-tf-killed.png` | 2a298447ce501981aaf82f5dd9a9fd75 | after the kill: "You have died. Release to the nearest graveyard?", Release enabled |
