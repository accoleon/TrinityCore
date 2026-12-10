# Entombed Sentinels (DungeonEncounter 3445), raid finder wing 3317, three fresh-roster organic pulls

Slice `i1708` on the `bots` tip 04af98082d. Config: `Bot.Raid.Enabled = 1`, `Bot.Raid.DungeonId = "3317"`,
`Bot.Raid.PartiesPerWing = 3`, `Bot.Debug.SpellHits = 1`, `Bot.Debug.CombatMetrics = 1`.
Rosters: `wing-ta/tb/tc.stage` (the `wing1-sj.stage` roster under fresh suffixes, staged together as one file);
`release-ta-tc.stage` (goal none) was staged after the kills so no roster went on to Vashnik.

| pull | instance | kill | deaths | raid dps |
|---|---|---|---|---|
| 1 (ta) | 1 | 188.8 s | 0 | 1779856 |
| 2 (tc) | 3 | 237.7 s | 0 | 1453104 |
| 3 (tb) | 2 | 217.3 s | 0 | 1492740 |

Median 217.3 s against the 271 s limit (Warcraft Logs raid finder median 217 s + 25%). `pull-N.txt/json` are
`telemetry i1708 encounter N --wcl` (and `--json`).

## Clinging Murk walk-outs (players within 8 yd of the bearer when the aura lands; `clinging-murk.txt`)

| instance | bearers (t): players within 8 yd |
|---|---|
| 1 (ta) | Andersta 26 s: 2; Andersta 102 s: 1; Korbanta 143 s: 6 |
| 3 (tc) | Yvestc 26 s: 1; Kevyntc 102 s: 1; Jaysontc 143 s: 1; Jaysontc 222 s: 1 |
| 2 (tb) | Jaysontb 26 s: 6; Zenettb 102 s: 13; Elrondtb 143 s: 12; Joeltb 222 s: 20 |

## Finding: walk-out destination z = 0 (not applied, not verified)

`walk-out-moves.txt` (the `Combat.encounter.move` rows, `why` walk_out): in instance 2 every bearer's order has
`dest_z` 0 and a `path_yd` of about 458 (the bot stands at z 457.7), so the spline climbs a 458 yd line and the
bot advances 0.45 yd/s toward its spot (Jaysontb: 20.8 yd to the spot at the start, 18.4 yd 8 s later). Elsewhere
`dest_z` is 454.5 or 457.85 and the walk is 16 yd. Cause: `BotAI::UpdateEncounterWalkOut` recomputes the floor with
`UpdateAllowedPositionZ` from the bot's own height, after `EscapeSpotUsable` accepted the spot at its own floor.
`walkout-z-untested.patch` stores the accepted floor instead; it was not built into the slice or run.
Kill time does not depend on it: the three pulls killed within the limit.

## Part 2: recording (`rec/`)

Slice `i1708rec` (a fresh slice, `bots` tip 70f575bf4e7e: the tip moved after the pulls above). Self-bot Protection warrior
Rayna (`bots spec`, `bots talents Rayna warrior-protection-default`, Hero-track gear by `.additem` with bonus ids:
`rec/gear.test`, bags cleared with `rec/clear.test`, `rec/free-bags*.test`), the roster minus its Protection warrior
(`rec/rec-ta.stage`), `launch --no-harness`, `record start` before `enter-world`, Raid Finder tab, `/run
RaidFinderQueueFrame_SetRaid(3317)`, a real click on Find Group. Rayna's item level 327.9.
Entombed Sentinels: kill 155.4 s, 0 deaths (`rec/encounters.txt`, `rec/encounter-1.txt`, `.json`);
Clinging Murk bearers Keelorta, Morgrenta, Wghuntta: 1 player within 8 yd each.
Take: 69811 video packets, 1163.5 s, started 02:34:40 PST; the Raid Finder panel opens at 154 s.
