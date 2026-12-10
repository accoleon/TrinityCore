# i1730 - the finder's queue reopens on the client after the zone-in

Cause: `WorldSession::HandleDFGetJoinStatus` (`src/server/game/Handlers/LFGHandler.cpp`) answers the
client's `CMSG_DF_GET_JOIN_STATUS`, which the client sends after every map change, with two
`SMSG_LFG_UPDATE_STATUS` built from `GetLfgStatus` (Reason 16 UPDATE_STATUS, state DUNGEON). For that
state `SendLfgUpdateStatus` sets `Joined = 1`, `LfgJoined = 1`, `NotifyUI = 1`. The client already
holds REMOVED_FROM_QUEUE from `LFGMgr::UpdateProposal` and reads GetLFGMode = "lfgparty"; the re-sent
Joined status reopens its queue (LFG_UPDATE with GetLFGMode "suspended") and prints
ERR_LFG_JOINED_RF_QUEUE / ERR_LFG_JOINED_QUEUE ("You are now queued in the Raid Finder." /
"... Dungeon Finder."). The 5-player finder shows the same message: the fault is not raid finder specific.

Fix: in the DUNGEON and FINISHED_DUNGEON states the handler sends nothing.

Client acceptance: `rf-zonein.test` (`./client.sh i1730 run-test .../rf-zonein.test`, exit 0).
Raw windows: `RAW-WINDOWS.md`.
