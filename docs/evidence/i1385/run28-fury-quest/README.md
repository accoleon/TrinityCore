# Run 28: instance-entry quests (Fury of the Dead)

Change: `world.bot_instance_entry_quest` (map_id, quest_id, giver_entry) names the quests a bot takes from a creature at an
instance entrance; the run's first gather (`BotDungeonMgr::UpdateEntryQuests`) walks each member that has not been rewarded
to the giver, accepts and turns the quest in, and the party's first pull waits (30 s bound) for members still owing one.
Row: map 3004, quest 96794, giver 265781.

Entry 1 (25 fresh bots, wing 1 raid finder 3316): all 25 walked, accepted and turned in (`entry1-entry-quest-rows.txt`,
walk 1.0-2.2 s each, last done 2.57 s after zone-in); `entry2-auras.txt` has `.bots aura` for every bot (present, effects 0=6).
Zone-in (`run enter`) to first pull: 19.7 s (917525 -> 937238 ms). Entry 2 (after `saveall` and a worldserver restart, all
rewarded): 0 entry_quest rows, zone-in to first pull 27.1 s (074461 -> 101575). `gather-times.txt` has the raw timestamps.
