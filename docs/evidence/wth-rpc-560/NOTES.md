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

## Secure verbs (`.wth do`, `.wth seval`, prefix WTHS)
Server: `.wth do <p> target <unitOrName>|cleartarget`, `.wth seval <p> <lua>`; same RBAC 1021, id counter and `_issued` record; `SendRequest(..., prefix)`
refuses with "secure carrier not loaded - launch --mods Interface" when WTHS is not registered; client-originated WTHS is dropped like WTHQ
(the WARN text says "WTHQ" for both prefixes). Client: `WthSecure.lua` (copy here), installed with `addon install --from ... --block ...`, launched `--mods Interface`.
Results (roundtrip-output.txt, `RELAUNCH=1 bash roundtrip.sh`, cases 1-13 all PASS as written):
- 9 do cleartarget/target: `{"action":"cleartarget","exists":false,...,"secure":true}`, `{"action":"target","arg":"Andra","exists":true,"isSelf":true,"name":"Andra","secure":true}`; `get target` agrees. No keypress, F1 dropped.
- NEGATIVE FINDING (cases 10/11): a secure `seval` is impossible. The block itself is untainted (issecure() true in the CHAT_MSG_ADDON handler, TargetUnit works), but
  any dynamic code taints: after `loadstring` (even before running the chunk) `issecure()` is false; also with `RunScript` and `securecallfunction(loadedchunk)`.
  So `seval return issecure()` -> `{"results":[false],"secure":false}` and `seval return UnitHealth("player")+0` -> ok=0 with the secret-number error, identical to `eval`
  (error text names `*** ForceTaint_Strong ***`). The tests assert that measured behaviour. Use fixed verbs for protected actions; extend by adding verbs to WthSecure.lua.
  A secret number is only readable through fixed code that encodes it (it comes back as "<secret>" in `get target`).
- 12 forged WTHS from the client: `WARN WTH dropped client-originated WTHQ addon message ... '998 cleartarget'`, no `WTH reply req=998`.
- 13 relaunch without `--mods`: `.wth seval`/`.wth do` -> `wth: secure carrier not loaded - launch --mods Interface`; `eval return WTH_SECURE ~= nil` -> [false] (the block did not load).
- Client logs (Logs/, Errors/ in the slice client tree): no Lua errors or Flags.lua mentions.
- Open: each `do` reply (sent from a C_Timer.After callback, 0.2 s after the action) arrives twice at the server though the Lua send ran once (diag: one handle, one send, one step);
  the second is dropped by the `_issued` check with `WARN WTH dropped reply req=<n> ... not issued`. seval replies (sent in the handler) are not duplicated. Cause unknown.

## Final cleanup (user decision: "Remove seval")
`.wth seval` is removed (server verb, WTHS dispatch, the carrier's loadstring path); the carrier never calls loadstring. The reason is the measurement above:
every dynamic-code route (loadstring, RunScript, securecallfunction of a chunk) taints, so seval could never be secure. Kept: `.wth get|eval|do`.
The forged-request WARN now names the dropped prefix (`WTHQ` or `WTHS`). roundtrip.sh cases: 10 = `eval return issecure()` -> [false] (do replies carry secure=true, 9a/9c);
11 = eval secret arithmetic -> ok=0 with the secret error; 13 = without --mods `.wth do` refuses with "secure carrier not loaded". All PASS (roundtrip-output.txt).
Duplicate `do` reply: tried sending the reply synchronously in the handler instead of the 0.2 s timer - the duplicate PERSISTED (req=1,2: INFO reply then WARN "not issued"), so
the timer was kept (it lets the target change settle before the state is read). The copy is dropped by the server `_issued` check; cause left unknown.
