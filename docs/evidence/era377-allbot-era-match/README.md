# Item 377: all-bot QueueParty era match (slice-era377, 2026-10-09)

Setup: 5 bots online at Chromie record 16 (df), Bot.Dungeon.QueueWithoutPlayer = 1,
Bot.Dungeon.DungeonId = 8 (SFK, expansion 0), no `.bots chromietime` command.
Before (slice nav374, 2026-10-08): `Only 0/5 bots could be seated for the dungeon 8 queue ... 5 outside its era`.

After (Bots/Server.log, verbatim):
    Bot 'Trailbot' entered Chromie Time 5 (cata) to queue dungeon 8 (was record 16, df); it goes back when it leaves the finder.
    Bot 'Trailbot' queued for dungeon 8 as Tank (roles 0x03, state queued).
    (same pair for Furybot, Levelbot, Everard, Hadrian)
    Proposal 2 is complete (dungeon 8): 5 member(s) accepted, the group is made.
`.bots dungeon`: `Bots: 5 logged in, 5 queued by this manager (... in dungeon 5)`, last column `5 (back to 16)`.

Restore: `bots logout Hadrian` ->
    Bot 'Hadrian' left the finder (it is logging out): back in Chromie Time 16 (df), the timeline this manager moved it off to fill the dungeon 8 wait.
characters row: Hadrian chromieTimeExpansionId = 16 (the other four stay 5 while in the run).
Lock cause other than era / level band: still skipped (candidate only when EraRecordToQueue returns a record; join re-reads the lock map after the move and puts the era back).
