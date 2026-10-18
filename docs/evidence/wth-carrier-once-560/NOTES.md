# Item 560 follow-up: does the guard make each `.wth do` answer once?  RESULT: NO - guard is not the cause

Slice wthonce560, char Andra, client 12.1.5.70448 (toc number the client reports: 120105), `addon install --secure`, `launch --mods Interface`.

## Findings
1. **Setup trap**: `tools/client-testing/addons/WowTestHarness/WowTestHarness.toc` says `## Interface: 120107` (commit d7169dc) but this client's
   `select(4,GetBuildInfo())` is **120105**; `C_AddOns.GetAddOnEnableState`/info reason = `INCOMPATIBLE`, so the whole harness (RPC.lua, WTHQ prefix) did not load:
   `.wth get Andra ping` -> `wth: target's client has not registered the WTHQ addon prefix`. `.wth do` still worked (carrier is in Flags.lua, WTHS). Slice fix used:
   `sed -i 's/120107/120105/'` on the installed toc in the slice client tree (tools not touched). Needs a tools-side fix (toc number follows the client's real toc version).
2. roundtrip.sh (copy here, S=wthonce560): 15/16 lines PASS (roundtrip-output.txt). Only case 3 FAILs: it expects quest 80000 in the questlog, which this slice's char does not have (precondition, unrelated; reply itself ok=1).
3. **Acceptance "0 dropped replies" FAILS**: over the run 17 `WTH dropped reply` lines (dropped-count.txt, dropped-lines.txt); every `.wth do` reply (req 15,17, 22..31, 32) is
   followed by `WARN WTH dropped reply req=<n> ... not issued`. 10 extra do requests (req 22-31): 10 `WTH reply req=` lines, each `"secure":true` (last-replies.txt), plus 10 dropped copies.
4. **Why the guard does not matter**: diagnostic copy `WthSecure-diag.lua` (counters WTH_RUNS/WTH_HANDLES/WTH_SENDS before/inside the block), after one `.wth do`:
   `.wth eval Andra return WTH_RUNS, WTH_HANDLES, WTH_SENDS` -> `{"results":[1,1,1]}`. The block runs ONCE in this client (Flags.lua loaded once, not twice), one handler call, one sendChunks,
   yet the server still gets two WTHR packets for the id. So the duplicate is not a second carrier frame; it is either the client sending one SendAddonMessage twice (timer-callback path; eval replies sent from the handler are not duplicated) or the server seeing it twice. Not isolated.
5. Lua errors: no BugGrabber; `Logs/` has no Lua error log; `.wth do/get/eval` replies all succeeded; `addon dump` could not refresh (typed /reload did not reach game). Nothing observed.

## Left
- Find who sends/receives WTHR twice for a timer-sent reply: try a client-side counter around `SendAddonMessage` return (r) / log `r` value, and a server-side log of the raw WTHR packet (BotWth::HandleReply entry, sender+id) to see whether two packets arrive.
- Try `C_Timer_After(0, ...)`/sending with `me()` target vs `"WHISPER", UnitName("player")` forms, or sending REP from the CHAT_MSG_ADDON event instead of the timer plus `C_Timer` for the state read only.
- Fix WowTestHarness.toc number (finding 1).
- The server-side `_issued` erase-on-complete makes the duplicate harmless (dropped with a WARN), but acceptance asked for 0 WARNs.
