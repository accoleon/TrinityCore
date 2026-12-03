# Item 1366: a front-arc escape spot is in time for the cast, else the arc is left straight out

Staging: con.sh, parties.sh (parties e g d b: Protection Warrior, Restoration Shaman / Preservation Evoker / Holy Priest /
Restoration Druid, 3 Frost Mage), create.sh, level.sh, gear90.sh (from i1362), pointed at slice-i1366; the queue is
Bot.Dungeon.QueueWithoutPlayer = 1, DungeonId = 3051, PartiesPerDungeon = 4.
Reads: progress.sql, slam-hits.sql, arc-reach.sql, party-stats.sql (as i1362), front-arc-new.sql (the new front_arc fields).
Outputs: *.txt. Raw log: none archived.

Run 2 (367be78f0e): outputs `*-run2.txt` (run-2 events only: events before t=1796322355000 deleted from a copy of bots-events.sqlite),
`bonespiked-run2.txt` (non-tank Bonespiked 1235405 periodic ticks). Parties e, g, d never fought The Hoardmonger (gate 921911 `timeout`,
step 1 `no_progress`/`gave_up`); party b did (pull 1796323380750, kill 1796323518027).
