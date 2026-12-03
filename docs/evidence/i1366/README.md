# Item 1366: a front-arc escape spot is in time for the cast, else the arc is left straight out

Staging: con.sh, parties.sh (parties e g d b: Protection Warrior, Restoration Shaman / Preservation Evoker / Holy Priest /
Restoration Druid, 3 Frost Mage), create.sh, level.sh, gear90.sh (from i1362), pointed at slice-i1366; the queue is
Bot.Dungeon.QueueWithoutPlayer = 1, DungeonId = 3051, PartiesPerDungeon = 4.
Reads: progress.sql, slam-hits.sql, arc-reach.sql, party-stats.sql (as i1362), front-arc-new.sql (the new front_arc fields).
Outputs: *.txt. Raw log: none archived.
