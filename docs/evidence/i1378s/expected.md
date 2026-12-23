# Item 1378: what one week of Prey gives

Sources: G = the saved Wowhead guide "Prey Guide for Midnight - Unlocking, Hunts, and Rewards" (patch 12.1);
D = client DB2; W = world tables prey_reward_* (2026_12_23_01_world_prey_rewards.sql); E = an amount no source gives
(estimate).

| per hunt | Normal | Hard | Nightmare | source |
|---|---|---|---|---|
| hunts 1 and 2 of the difficulty in the week | Preyhunter's Adventurer Chest 275918 | Veteran Chest 275822 | Champion Chest 275726 | G: first two hunts per difficulty give a chest with gear |
| equipment in the chest | item level 266 (Adventurer 1/6) | 279 (Veteran 1/6) | 292 (Champion 1/6) | G, D (bonus lists 12817, 12825, 12833) |
| hunt 3 on of the difficulty | Sack 275919 | 275917 | 275728 | G: no chest, more gold and materials |
| Mistcrest | 10 Adventurer (3442) | 10 Veteran (3443) | 10 Champion (3444) + 5 Hero (3445) | G |
| Coffer Key Shards (3310) | 25 | 35 | 50 | G names them; amounts E |
| Remnants of Anguish (3392) | 50 | 75 | 100 | G names them; amounts E |
| gold in the chest or sack | 125 | 150 | 175 | item text of 269005-269007; a retail Champion chest gave 175 |
| Voidlight Marl (3316) | 120 | 140 | 160 | 160 from a retail Champion chest; others E |
| profession material | 1 of 6, 50% in a chest, always in a sack | | | E |
| Corrosive Souls 273000 | 50% in each of the week's first four containers | | | item text "a chance"; 50% E |

Preyhunter's Journey (currency 3515, faction 2808, 4000 per rank, 10 ranks) by hunt number of the week, all
difficulties together (G): hunt 1 5000, hunts 2 to 4 1000 each, hunt 5 on 50 each. After 4 hunts 8000 = rank 2; after
15 hunts 8550 = rank 2.

Great Vault, World row (D: WeeklyRewardChestThreshold 137, 138, 139; MythicPlusSeasonRewardLevels of activity tiers
250, 251, 252): slot 1 opens at 2 hunts, slot 2 at 4, slot 3 at 8. A slot's reward level is that of the threshold-th
best activity of the week: Normal 279 (Veteran 1/6), Hard 292 (Champion 1/6), Nightmare 305 (Hero 1/6) (G, D).

Weekly cap (G): 15 hunts. The guide says nothing about a 16th; the Hunt Table refuses to accept one
(PreyHuntMgr::CanAcceptHunt), so it gives nothing. The "Hunts Available" bar counts 15 - hunts down.

Vendors (rank conditions are the client's PlayerConditionIDs 158339-158348, prices from AllTheThings): Construct
Ali'a 258181 sells Sturdy Silvermoon Crate Lid 278123 (rank 1, 100 Remnants) and Mysterious Sin'dorei Candlestick
278126 (rank 2, 100 Remnants).

In the guide and not built: the Nebulous Voidcore bonus roll after a hunt; Afflicted and Tormented Souls (Delve drops).
