# Item 1362: Earthshatter Slam escape spots keep a clearance across the front-arc edge; the front-arc scan reaches past the search range

Staging scripts (from i1358): con.sh, parties.sh (parties e and g), create.sh, level.sh, gear90.sh.
Reads: progress.sql, party-stats.sql, slam-hits.sql (every Earthshatter Slam 1234021 hit on a non-tank member against
its last front_arc spot), arc-reach.sql (every front_arc event on a non-tank member with its distance from the boss).
Outputs of the reads on run 1: progress.txt, party-stats.txt, slam-hits.txt, arc-reach.txt.
Raw windows: RAW-WINDOWS.md.
