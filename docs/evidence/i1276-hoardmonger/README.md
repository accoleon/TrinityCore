# Item 1276: The Hoardmonger's Food Offering urns

Slice `slice-i1276`, finder-formed all-bot party (Hmtank, Hmheal, Hmmagea/b/c, level 90; `create.sh`, `gear90.sh`, `parties.sh`, `con.sh`
from item 1219's recipe). `server-lines.txt` is the scripts.nalorakk excerpt of the run (gather 1/6 .. boss DONE), `gate-rows.txt` the
bots' gate events (`bots-events.sqlite`, feature `gate`), `acceptance.check` the PASS table (`observe slice-i1276 check --since-boot`).
Check C (evade): after the boss engaged, the party was moved out with `bots place` (state 1 -> 2 -> 0), the retry engaged
(state 1) and the party killed him (state 3): the boss was attackable after the evade without any urn.
