# Item 560 slice B: `.wth` GM-console -> client addon RPC bridge (read ops)

Server: `src/server/game/Bots/BotWth.{h,cpp}` (SendRequest / HandleReply / HandleForgedRequest), commands in
`BotCommands.cpp` (`wthCommandTable`, `.wth get|eval`), intercept in `ChatHandler.cpp` `HandleChatAddonMessage`
(before CanSpeak/UpdateSpeakTime and the 255 check). RBAC 1021 `RBAC_PERM_COMMAND_WTH`, auth migration
`sql/updates/auth/master/2026_10_15_01_auth_wth_command.sql` (`wow-sql-migration check`: verdict ok, auth pending=1, applied on boot: row 1021 present).
Addon: `RPC.lua` (copy here) + `addon-wip.diff` (toc line). Reply body convention: reassembled body = `1|0` (ok) + compact JSON.

`server.wth` reaches Server.log with NO config change: `Logger.server=3,Console Server` is the parent, INFO lines appear.

Verdicts (roundtrip.sh, output in roundtrip-output.txt; all 7 PASS, exit 0): 1 ping req=10, 2 target req=11 (name Andra; health is a secret
value -> "<secret>"), 3 questlog req=20 (80000/80004/80012 present, quests added by in-client GM chat `.quest add`, since a console line cannot target
a player; quests 26/28/33/783 are "not found" in this world DB), 4 lfg (available=true; members/proposal/queued from LFG.Probe*), 5 eval 1+1 -> {"results":[2]},
6 1000-byte eval string (5 chunks) reassembled, 7 forgery: `WARN WTH dropped client-originated WTHQ addon message from account 1: '999 eval return 1'`,
no `WTH reply req=999` ever.

Chunking/throttle: a 2.5 KB reply (eval string.rep x250, 2561-char log line, 11 chunks) arrived whole. After 26 replies / 103 chunks
(240-byte chunks, 50 ms pacing) `WowTestHarnessRPC` = {chunksSent=103, throttled=0, retries=0, rejected=0}; no throttle seen at this pace.
Sample line: `WTH reply req=27 player=Andra ok=1 json={"results":[{"chunksSent":103,"rejected":0,"replies":26,"requests":27,"retries":0,"throttled":0}]}`.

Open: a chunk split mid-UTF-8 sequence is untested; `isComplete` was added after the running client loaded the addon (needs a relaunch to show);
the console `.quest add` cannot target; roundtrip.sh needs the client in world and uses `./client.sh key F1` + `type` only for setup; the pending-reply map is world-thread only (no lock).

## Review fix (unissued reply ids)
`BotWth::HandleReply` now accepts a WTHR reply only for a (guid,id) recorded by `SendRequest` (30 s TTL, pruned in `Prune`, erased on completion);
otherwise `WARN WTH dropped reply req=<n> from <name>: id was not issued to this player (or expired)` once per id. Re-run after rebuild + client relaunch
(isComplete now present): all 8 cases PASS (roundtrip-output.txt, ids restart at 1 after the reboot). Case 8: `WARN WTH dropped reply req=4242 from Andra: id was not issued to this player (or expired)`, no `WTH reply req=4242`.
