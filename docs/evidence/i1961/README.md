# Item 1961: kill rows credited by a spell click

- `explorers.stage` - wave 1 stages it as is (guids 95-97); wave 2 with `--suffix b` (guids 98-100).
- `explorers.check` - wave 2 state read after `saveall`: fails, two of three bots stop at `accept 66074`.
- `events.tsv` - credit, step and death event ids of both waves.
- `reach.py`, `reach.tsv` - guide kill/mob rows whose objective meets the offline part of the click gates.

## Waves

Wave 1 (commit 61d4e3eb595). Objective 2 is credited by the spell click on all three bots. Explorb's objective 3 is
credited by the kill path's friendly-creature credit (event 2569) while a Proto-Drake attacks it: the click is gated
out of combat. Commit 0d73d0dece0 makes the row wait for the fight to end.

Wave 2 (0d73d0dece0). Explorbb: gameobject 4182, click 189055 4488, click 189052 5538, cursor past step_order 46.
Explorab and Explorcb: objectives 1 and 2 credited, then `accept_refused` on `accept 66074` (step_order 42), so
rows 44 and 46 are not reached.

`accept 66074` is a row of another quest: 66074 has no creature, gameobject or item starter. Some bots pass it at the
guide point (Explorb 2302, Explorbb 4852); the others are refused (3135, 3143, 5974, 6289). Explora's retry stops the
bot with `no_starter` (event 3934).

## Reach (`reach.tsv`, 174 rows, 15 quests)

The TSV applies: MONSTER objective, a spell-click creature whose spell credits the entry, no other spawned creature
with KillCredit for the entry. The runtime gate on an attackable creature of the entry near the bot is not applied;
`spawn_factions` shows what it meets.

| quests | entry spawns | a kill as the way to the credit |
|---|---|---|
| 46727, 66001, 66788, 86805, 96525, 70122 obj. 2 | none | never: nothing to kill |
| 40378, 55879, 59942, 65848, 70041, 70061, 86806, 86850, 70122 obj. 3 | faction 35, friendly | never: no attackable creature; no SmartAI death credit |
| 26250 | faction 2253, hostile to players (Mor'norokk the Hateful) | the creature is attackable, so while it is near the kill path keeps the row |

## Waves 3 to 5 (review of waves 1 and 2)

`events-waves3-5.tsv` (UTC times).

- `accept 66074` refused: the spell click made Archivist Rellid the last interaction, which `DoAccept` took as the
  giver of a quest nothing starts, so the bot walked back to it. The kill of Primal Scythid Queen, which spawns at the
  row's point, gives the quest. The accept row now holds her as the target layer's objective and waits for her respawn.
- Lava deaths at (3490, -1711): the trip of row 44 ended at the row's point and the bot walked from there through the
  lava ring around Spelunker Lockeye (every bot of wave 3 died there, 102 three times). The row's trip now goes to
  the clicked creature's spawn, where the router flies over the liquid: no lava tick and no death after that change.
- Wave 4 (`--suffix d`) and wave 5 (`hunter.stage`): bots 102, 104, 105, 106 and 107 credit objective 3 by the spell
  click on 189052 and turn the quest in. 106 (a hunter whose pet held the queen) stood idle until the queen was the
  row's objective.
- Several bots at one queen share her one tap per respawn (about 125 s): 102, 103, 105 and 106 spent an accept budget on
  that and passed on the retry. A staged bot's retry waits for a restart (`Pool.hold.kept`).
- 95 and 97 of wave 1 stayed offline at step_order 42 after their first failure and were not retried on the final build.
- All bots then stop at step_order 52 (quest 70125, credit entry 193817), which is not part of this item.
