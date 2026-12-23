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
