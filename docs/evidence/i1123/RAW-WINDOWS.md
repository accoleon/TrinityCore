# i1123 raw windows

Slice `slice-i1123`, dungeon 12 (Stormwind Stockade, map 34), `Bot.Dungeon.QueueWithoutPlayer = 1`,
`Bot.Dungeon.PartiesPerDungeon = 5`, 25 level 22 bots per run (5 tanks, 5 priests, 15 damage dealers).

| run | binary | tanks | raw file (md5) |
|---|---|---|---|
| A | fe67bfb2ba5d | Tankwar 73, Tankpal 66, Tankdru 104, Tankmon 268, Tankdeh 581 | `stacks/evidence-archive-2026-11-19/docs/evidence/i1123-runA/bots-events.sqlite` (6b1ceaa8deb39c2f84961979f02d3746), `.../i1123-runA/Server.log` (c7267ad6c33b55801583dcd2f65988bc) |
| B | dd157e5f9b83 | Twarb 73, Tpalb 66, Tdrub 104, Tmonb 268, Tdehb 581 | `stacks/evidence-archive-2026-11-19/docs/evidence/i1123-runB/bots-events.sqlite` (c2687cda42a54a7db11667e2f122fdcf; holds run A's rows too), `.../i1123-runB/Server.log` (364fe1a7b663097d3954731e4d9f7f17) |

Rows read: `Items.gear.role_set`, `Items.gear.role_set_deferred`, `Items.gear.role_piece`,
`Items.gear.equipped`, `Items.gear.hands`, `Combat.rotation.engage` / `fight_end`, `Death.*`.
`tanks.check` is run B's worn-slot acceptance (characters DB after `saveall`).
