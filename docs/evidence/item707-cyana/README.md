# item707-cyana - 39663 On Felbat Wings turn-in, 38728 The Keystone from Cyana 97297 (slice-707b)

Acceptance: `observe slice-707b check --since-boot docs/evidence/item707-cyana/acceptance.check` -> `acceptance.check.out`
(26 passed, 0 failed). Counts: `counts.txt`. Counterfactual: `counterfactual.txt`. Raw windows: `RAW-WINDOWS.md`.

Staging (per the brief): fresh DH bot (`.bots create <n> 4 12`, `.bots mode <n> staged`), the 18 guide turn-ins before
step 56 rewarded by `.bots quest <n> reward` (Havoc branch 39517/39516), `.bots quest <n> add 39663` + `complete 39663`,
`.bots teleport <n> 1470.5 1411.5 244.0 1481` (Cyana's spawn), `.bots guide stage <n> 56`. Felbat run: 39663 added (not
completed), `.bots teleport Felhamd creature 96653`, `.bots guide stage Felhamd 53`.

| bot (guid) | build | result |
|---|---|---|
| Felhama (35) | unfixed 89305c2961 | 3 turn-in retries, ledger `turnin_ender_not_spawned` "creature enders 97297 ... bot phases 7" (no bot_stopped row: the bot keeps retrying) |
| Felhamb (36) | fix 60fc83a5a7 | 39663 turned in, 38728 accepted; Jace 97959 engage `in combat false` (faction 954) -> migration 05; then killed Tyranna on its kill step |
| Felhamc (37) | fix + 05 | 39663 turned in, 38728 accepted, texts 0/1 5 s apart; Tyranna was dead (Felhamb), no engage |
| Felhamd (38) | fix + 05 | Izal gossip 18776 credit, felbat ride to the Fel Hammer, 39663 turned in, 38728 accepted (Tyranna still dead) |
| Felhame (39) | fix + 05 | after Tyranna's 180 s respawn: 39663 turned in, 38728 accepted, text 0 04:35:48, text 1 04:35:53, all four Illidari `in combat true` |

Script logging: `npc_cyana_nightglaive_fel_hammer` logs at DEBUG on `scripts.ai.mardum`; the slice conf routes it to a
timestamped appender (`Appender.Mardum=2,2,1,/logs/Mardum.log,w`, `Logger.scripts.ai.mardum=2,Server Mardum`). Live
config does not carry the logger, so the lines are silent there.
