# Item 903 - type-10 Hero's Call / Warchief's Command boards as quest givers

Slice `slice-903`. Unpatched run: binary `53a5ec3d8c` (bots tip). Patched run: `eb7020f62b`.
Acceptance: `acceptance.check` (bot, client, boot errors) and `board-accept.test` (client).

## Staging note: the bot's race

Night Elf Starter step 102 (quest 28490, `bot_guide_step` id 20852) carries an `only` condition for
Draenei/Dwarf/Gnome/Human. A Night Elf bot skips it as a guide variant (`bots-28490.log`, Elfboard:
`step 229 (accept) quest 28490: cond only=false skip (alt 0: race 11; alt 1: race 3; alt 2: race 7; alt 3: race 1)`),
so both runs use a level-10 Human warrior bot (race 1) staged on the same guide step at the same spot:
`.bots create <n> 1 1 0`, `.bots mode <n> staged`, `.bots login <n>`, `.character level <n> 10`,
`.bots teleport <n> 9952 2497 1317 1`, `.bots guide stage <n> 102 Leveling Guides\Starter Guides\Night Elf Starter`.

## Counterfactual (unpatched 53a5ec3d8c, bot Humboard)

`telemetry-28490.log` event 2370:
`Guide.quest.problem {"step":229,"quest":28490,"reason":"no_starter",...,"detail":"only a gameobject_queststarter row (gameobject entry 207321, type 10 - not QUESTGIVER, so the core refuses the interaction); guide point (9951, 2496) is 0 yd away","recorded":true}`
then 2371 `Guide.step.failed` (reason `no_starter`). No `Guide.quest.accepted` for 28490.

## Patched (eb7020f62b, bot Herocall guid 50)

`telemetry-28490.log` event 3874:
`Guide.quest.accepted {"step":229,"quest":28490,"quest_level":10,"from":"gameobject","entry":207321,"giver_guid":"GameObject-0-1-1-0-207321-0000000211"}`
and `character_queststatus` guid 50 quest 28490 status 1 after `saveall`.

## Client (patched, Mabel guid 33, Worgen, Alliance, `.levelup 3` -> 10)

`board-accept.test`: run-test exit 0, evidence `board-accept.wth.log`. The client's soft-interact
target is `GameObject-0-1-0-0-207320-0000000640`, the INTERACTTARGET key opens the gossip frame whose
`C_GossipInfo.GetAvailableQuests()` holds 28567 (twice: a second use right after closing still lists it),
the detail frame shows 28567 "Hero's Call: Loch Modan!", the quest log holds it after `AcceptQuest()`,
and `character_queststatus` guid 33 quest 28567 status 1.

## Boot errors (`dberrors-quest_relation_gameobject.log`)

| binary | `quest_relation_gameobject` occurrences |
|---|---|
| unpatched 53a5ec3d8c | 181 |
| patched eb7020f62b | 50 (181 - 131 GOOBER relation rows, the brief's query on this slice's world DB) |

The verification plan's grep `gameobject entry \((207279|20732[0-5]|20831[67]|1557|202766)\)` counts 0
in the patched boot's DBErrors.log (`acceptance.check` line 9).
