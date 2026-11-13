# Raw windows - heal-predict-995

Bots.log windows of slice-i995 (line order is the log's write order; Bots.log carries no timestamps),
archived under `stacks/evidence-archive-2026-11-13/docs/evidence/heal-predict-995/`:

| file | what | md5 |
|---|---|---|
| `sfk-bots.log` | Shadowfang Keep (map 33) pull, Korban (Discipline 256) / Rayna (Protection 73) / Waylen (Frost) | 26d4298609aa664d9a89c936e568b7e5 |
| `grimlok-bots.log` | Grimlok 4854 via `.bots enemycast`, HEALTH_PCT prediction of 11892 (snapshot) | 45df3aecbe0b99d4378030f126e8d362 |
| `grimlok-bots-full.log` | the same boot, rotated file | 28fa471399ac927d66e2bceae987f51e |
| `caseA-on-bots.log` | item 766 case A (and the first case D attempt), key on | c9c8a3308346b4591b398ae8acca1515 |
| `cases-on-bots.log` | item 766 cases C, B, D, key on | 68821f98a2d96c721bf928888b3a3705 |
| `cases-off-bots.log` | `Bot.Heal.IncomingPredict = 0`: cases D, A, B | b0a3a9953cf4afcce76bef8f67acdab9 |
| `predict-on.check.out` | `observe check predict-on.check` | 2ac4bee52944c91471253a562316c8e5 |
| `predict-off.check.out` | `observe check predict-off.check` (key-off boot) | 5c5d0e0d6b3969045b52e17c145134a0 |

## Run 2 (`stacks/evidence-archive-2026-11-13/docs/evidence/heal-predict-995/`, timestamped lines, UTC)

| file | what | md5 |
|---|---|---|
| `run2-boot-1913-766-cases-and-sfk-bots.log` | boot 19:13:46: item 766 cases A-D (key on), SFK pulls 19:18-19:24 | 93b314caaafaa423d4ae17897ed45a23 |
| `run2-boot-1924-bots.log` | boot 19:24:24 (rotation reload) | 4b20fca13ae786b4dd137dde8b14c0d9 |
| `run2-boot-1925-sfk-B-pass-bots.log` | boot 19:25:39: row 62 Pain Suppression (B), prune lines | 0014b4a84bf216d35c514731ba0448b2 |
| `run2-boot-1933-sfk-A-pass-bots.log` | boot 19:33:46: row 69 shield on the tank (A) | c863e06afd79899bc6df0bd36fb72b02 |
| `run2-key-off-bots.log` | boot with `Bot.Heal.IncomingPredict = 0` (E) | 61e56de9ef8fe6e6e62573c57d4f97d9 |
| `run2-predict-on.check.out`, `run2-predict-off.check.out` | the check tables | 38ee7c756a36153049c8c6ab0eebc868 (on), 720d8789f29b40cadf40d98dfdea6b6c (off) |

Run 3 tsan: stacks/evidence-archive-2026-11-13/docs/evidence/heal-predict-995/run3-tsan-gate.out (md5 fc4cbd5f8a9260a79861da5e1177b92b)
