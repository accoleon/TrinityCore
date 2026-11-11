# heal-predict-766 - projected-health party heal

Slice `slice-i766`. Party: Jayson (Monk, Mistweaver 270, level 28, the healer), Phillip (Rogue,
assassination, level 14, "Ann"), Halsey (Warrior, arms, level 14, "Bob"); grouped with
`.bots invite <bot> Jayson` from the console, goals `none`, standing at Westfall (-11130, 1160, 72).
Raw windows: `RAW-WINDOWS.md`. Checks: `predict-on.check` (Bot.Heal.PredictMs = 2500, 10/10 PASS) and
`predict-off.check` (Bot.Heal.PredictMs = 0 after a restart, 7/7 PASS).

| case | key 2500 (raw line) | key 0 (raw line) |
|---|---|---|
| A window: Halsey 60, Phillip 75, `.bots hurt Phillip 8 10` | first heal line after the hurt: `heals 'Phillip' with rotation spell 116670 (band 80%; 'Phillip' at 68%, projected 48%: net -8.0%/s (2 hits, 8.0% taken, 0.0% healed in 1.0 s))` + `heal predict: 'Phillip' (68% now, projected 48%) over 'Halsey' (63% now, projected 63%)` | first heal line after the hurt: `heals 'Halsey' with rotation spell 116670 (band 80%; 'Halsey' at 61%, projected 61%)`; 0 `heal predict:` |
| B cast bar: Halsey 60, `.bots enemycast Phillip 474 13322`, Phillip 63 | `heals 'Phillip' with rotation spell 116670 (band 80%; 'Phillip' at 63%, projected 58%: ... incoming 5% spell 13322 from 'Rogue Wizard' in 0.9 s)` written before `spellhit: Rogue Wizard ... spell 13322 -> Phillip amount 120` (120 / 2025 = 5.9%; 5 / 5.9 = 0.84) | first heal after the cast started: `heals 'Halsey' with rotation spell 116670 (band 80%; 'Halsey' at 63%, projected 63%)` |
| C melee: `.bots enemycast Phillip 42656 0` (Mercenary) | `... 'Phillip' at 64%, projected 49%: net -3.8%/s (3 hits, 17.8% taken, ...), incoming swing 5% (1 swings)`: measured mean hit 17.8 / 3 = 5.9% x 1 swing; 5 / 5.9 = 0.84 | - |
| D external: Phillip 50, `.bots hurt Phillip 8 10` | `heals 'Phillip' with rotation spell 116849 (band 35%; 'Phillip' at 46%, projected 31%: ...)` + `rotation cast spell 116849 on 'Phillip'` | `heals 'Phillip' with rotation spell 116849 (band 35%; 'Phillip' at 31%, projected 31%)` |

Melee creature query (Case C), world DB: creatures spawned in the Westfall box with no AIName, no
ScriptName and no `smart_scripts` row - `Mercenary` 42656 (faction 14, ContentTuningID 6 = levels
5-30, so it scales to Phillip's 14; BaseAttackTime 2000).
