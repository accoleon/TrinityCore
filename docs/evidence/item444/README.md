# item 444 - BotLfgMgr on the world thread

Call site: BotMgr::Update (BotMgr.cpp) -> BotLfgMgr::WorldTick; World::Update calls BotMgr::Update before sMapMgr->Update.
Slice conf: Bot.Dungeon.Enabled=1, Bot.Dungeon.QueueWithoutPlayer=1, Bot.Dungeon.DungeonId=12 (5 bots, levels 30-42).

Live run (uptime 10 min 50 s, 5/5 bots online):
- `Proposal 2 is complete (dungeon 12): 5 member(s) accepted, the group is made.`
- `Proposal 3 is complete (dungeon 12): 5 member(s) accepted, the group is made.`
- LFGScripts::OnAddMember x10 (Party-0-000000000001); db: online characters on map 34 (the dungeon) = 5
- logs count ASSERT|Segmentation|Crash = 0
