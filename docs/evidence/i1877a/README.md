# i1877a smoke (dead code and shared ids removal)

Stage: gnomer.stage (5 bots, level 30, `finder 14` Gnomeregan) on a 40-bot pool.
Window 00:26-00:52 PST (boot to last read, 26 min):
- Guide.quest.turned_in: 147 events from 17 distinct bots, first 08:27:12 UTC, last 08:51:36 UTC = about 360 turn-ins/hour.
- LFG party (Party-0-000000000002): entered Gnomeregan (Group.run enter), 70+ Group.pull kill events, no encounter row yet (first boss not reached in 18 min).
- No crash, segmentation or assertion line; DBErrors.log differs from the previous boot's only by one `group_member` duplicate entry (guid 2, member 115) from staging.
