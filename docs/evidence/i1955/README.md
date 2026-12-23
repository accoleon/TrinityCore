# Ornery Sweeper spawns (quest 91342)

World SQL: `sql/updates/world/master/2026_12_23_06_world_ornery_sweeper_spawns.sql`.

Stage: `sweepers.stage` (three level 81 bots at Zygor step 131, quest held, goal questing).
Check: `ornery-sweeper.check`, output `ornery-sweeper.check.txt`. Guide events: `quest-events.tsv` (UTC).
Raw logs and telemetry: `RAW-WINDOWS.md`.

| bot | step 131 open | 462990 8/8 | turned in (creature 258969) |
|---|---|---|---|
| Sweepcor (hunter) | 08:02:51 | 08:05:54 | 08:06:02 |
| Sweepbel (mage) | 08:02:51 | 08:07:38 | 08:07:57 |
| Sweepada (paladin) | 08:02:51 | 08:08:19 | 08:08:27 |

The bots fought the creature as level 80 for them (base level 90, bot level 81). Live walk destinations for all
nine spawns lie within 0.4 yd of the spawn z. No `skip_unreachable` event and no bot death.
Sweepada spends the first 92.6 s resting: the staged character starts with almost no mana.
