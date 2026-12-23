# Guarded hello-credit creature (quest 38235, guide step_order 12)

Result: pass at f790dc5954ed (run 6 below; the branch is rebased after it with no code change).

`guard-warrior.stage` puts a level 20 warrior beside Del'thanar Sagewood (93644), where the live bot stopped, with the
guards alive. A warrior has no mana gate, so the kill step runs in the tick its step opens.

Events in bots-events.sqlite (`RAW-WINDOWS.md`):

| run | build | bot, start | guard branch | outcome |
|---|---|---|---|---|
| 1-3 | 6c36795ad0ec | shadow priest, 38 yd away | not reached: the walk arrives with the guards dead | credited (1948, 3240, 4263) |
| 4 | 6c36795ad0ec | shadow priest beside the creature, no mana | not reached: it rests and is attacked first | credited (6762) |
| 5 | 6c36795ad0ec | warrior beside the creature | reached (7985: 91122, 91121) | fail: the target layer hunts every creature of the guards' entries across the camp, no credit in 95 s |
| 6 | f790dc5954ed | warrior beside the creature | reached (14004: 91121) | 14017 attacks the covering 91121; 14074 kills it; 14084 hello_credit 93644 credited 1 -> 2; 14089 step done after 5.6 s |

Run 6: no `kill_no_target`, no `bot_stopped` row, no death.

Not exercised: the fallback that walks up to the creature when no guard may be fought, and a bound group of several rows.
