# i1877a smoke (dead code and shared ids removal)

Stage: gnomer.stage (5 bots, level 30, `finder 14` Gnomeregan) on a 40-bot pool.
Window 00:26-00:52 PST (boot to last read, 26 min):
- Guide.quest.turned_in: 147 events from 17 distinct bots, first 08:27:12 UTC, last 08:51:36 UTC = about 360 turn-ins/hour.
- LFG party (Party-0-000000000002): entered Gnomeregan (Group.run enter), 70+ Group.pull kill events, no encounter row yet (first boss not reached in 18 min).
- No crash, segmentation or assertion line; DBErrors.log differs from the previous boot's only by one `group_member` duplicate entry (guid 2, member 115) from staging.

## Round 2: LFG leg with geared party (patched build 1a71716c5b)

Stage: `den.stage` = `docs/evidence/i1748a/dungeon-party.stage` (5 bots level 90: Guardian druid, Restoration druid, Frost DK,
Beast Mastery hunter, Arcane mage; equipped ilvl 330.7 / 328.9 / 275.9 / 283.5 / 312.1) plus `party ... finder 3051`
(Den of Nalorakk). Slice conf: Bot.AutoLogin.Min/Max 0 (no pool), Bot.Stage.SkipFinderItemLevel 1. Binary rebuilt from the
unchanged tree HEAD (`./dev-loop.sh --stack i1877a --force`; the restart had reseeded the deploy dir with the base build).
Gear provisioning at level 30 gave ilvl 1 in round 1, so the library-free route (a logged party's gear) was used.

- 08:55 UTC: `Staged group Party-0-000000000002 (leader Vorgufen): entered finder dungeon 3051 (Den of Nalorakk) as LFG group Party-0-000000000003: 5 members`
- 09:05:24 UTC: `BotEncounterReport: encounter 1 'The Hoardmonger' (DungeonEncounter 3207) ... closed kill after 18.5 s: 5 players, ... 0 deaths`
- 09:12:09 UTC: `BotEncounterReport: encounter 2 'Sentinel of Winter' (DungeonEncounter 3208) ... closed kill after 21.0 s: 5 players, ... 0 deaths`
- Two kills in about 17 min from entry, 0 wipes (`telemetry i1877a encounters`: 2 rows, both `kill`). Stopped there (acceptance: first two bosses within 40 min). Pass.
- The unpatched base was not run: the patched run passed.

### group_member duplicate (item 3)
The patched run's DBErrors.log shows it again, twice:
`INSERT INTO group_member (guid, memberGuid, memberFlags, subgroup, roles) VALUES(3, 118, 0, 0, 0)` -> `[1062] Duplicate entry '118'`, and the same for 121
(Vorgufen, Brachorhou). Source: the LFG group's `Group::AddMember` (src/server/game/Groups/Group.cpp:483, CHAR_INS_GROUP_MEMBER) runs
while the staged group's row for the same member is still in the table: the finder path removes the member from the staged group
(`BotLfgMgr.cpp:2280` `group->RemoveMember`, whose DELETE is Group.cpp:605 CHAR_DEL_GROUP_MEMBER). Both statements are
CONNECTION_ASYNC (several worker threads), so the INSERT can overtake the DELETE; group_member's primary key is memberGuid.
This is the stock core's ordering and the staged-group to LFG-group hand-over; no file this change touched is on the path
(the diff removes no-caller functions, the problem ledger set and the renamed-key table). Not run on the unpatched base; not fixed.
