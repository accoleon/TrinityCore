# Guarded hello-credit creature (quest 38235, guide step_order 12)

Result: the guard branch in `BotQuestMgr::DoKill` compiles and boots, and is **not exercised**: no
`hello-credit creature ... stands in a threat's aggro reach` diag in any of the three staged runs.

Each run stages the bot 38 yd from Del'thanar Sagewood, who stands at the guide point. The step's routed
walk owns the ticks until it arrives, so `DoKill` runs at the creature. In runs 1 and 3 a guard attacked the
bot on the way and was dead by the time `DoKill` ran; in run 2 the guards killed in run 1 had not respawned
(respawn times survive the restart). Each run credits the hello and leaves step_order 12.

Events in bots-events.sqlite (times PST):

| run | bot | guard events | credit |
|---|---|---|---|
| 1 | Guardhello | 1825 08:52:24 attack 91121 (in the way) | 1948 08:52:51 talk hello_credit 93644 credited 1 -> 2 |
| 2 | Guardhellob | none | 3240 08:57:17 talk hello_credit 93644 credited 1 -> 2 |
| 3 | Guardhelloc | 3692 09:00:24 attack 91121; 3798 09:00:46 91121 killed; 3841 09:00:53 91122 killed | 4263 09:02:29 talk hello_credit 93644 credited 1 -> 2 |

No `kill_no_target`, no `bot_stopped` row, no death event for the three bots.

Untested: a staging that reaches the creature by a flight (a start far enough from the guide point that the
trip flies and lands on it) may run `DoKill` before the guards engage.
