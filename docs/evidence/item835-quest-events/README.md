# item 835 - Guide quest.* / interact.* events

Slice `slice-835-questev`, bot `Qevtwo` (Human Warrior, level 1, `.bots guide stage Qevtwo 1 <Elwynn Forest (1-70)>`),
`Bot.EventLog.Level = 1`, build rev 83e2a5b5388f.

| file | content |
|---|---|
| `guide-steps-0-24.txt` | `bot_guide_step` rows (step_order 0-24) of the guide |
| `timeline.sql` / `timeline.out` | check 1: every Guide.step/quest/interact event of Qevtwo in `t, id` order |
| `oracle-entries.out` | check 2: giver/ender entry vs `creature_queststarter` / `creature_questender`, xp per turn-in |
| `oracle-objectives.out` | check 3: `required` vs `quest_objectives.Amount`/`ObjectID` |
| `text-gone.out` | check 4: the Bots.log count (0) |
| `startcheck-store.out` | check 5: startcheck's store lookup against Qevtwo |
| `botperf-quest_update_bot.out` | check 6: BOTPERF windows |
| `root-repo.patch` | `git apply` from the repo root: `tools/startcheck/startcheck`, its test, `docs/bot-events.md` |

## Rerun: objectives_done after the completing objective row (bot Qevthree, build rev b54ce05fb4c5)

`order.sql`/`rerun-order.out` (quests 47 and 60: the `to = required` objective row id 483/433 < `objectives_done` id 484/434),
`order2.sql`/`rerun-order2.out` (count of quests with done.id < completing objective id = 0),
`once.sql`/`rerun-once.out` (one `objectives_done` per quest).
