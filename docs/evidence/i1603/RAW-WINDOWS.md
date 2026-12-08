# i1603 raw windows

Telemetry timelines (`tools/telemetry/telemetry slice-i1603 timeline <bot> --kind '^(Guide\.(step|quest|interact)|Combat\.target\.(attack|decision)|Items\.loot\.looted)' --full`), quest 66556 "Ice Cave Ya Got There".

| file (under stacks/evidence-archive-2026-12-08/docs/evidence/i1603/) | md5 | window (PST) | build |
|---|---|---|---|
| baseline-testA-Icecave.log | 46e1e95f3471fa7cf0e1c92e52dbf01d | 11:03:47-11:05:45 | 214b4feab9 (bots tip) |
| testB-prefix-Icecavb.log | 678a1ae7bbc2ad948cc5f714b4de827f | 11:11:20-11:12:00 | 1192764617 (DoKill gate only) |
| testB-Icecavb.log | 12f29599b3c332e34799edccdf22915f | 11:16:24-11:17:13 | 3826be62e1 |
| testA-Icecave.log | 36c7b8d2152d1f43d59b27267e64d31c | 11:20:46-11:22:57 | 3826be62e1 |

- baseline-testA: step 695 credits 427297 at 11:04:59, step 696 credits 427185 at 11:05:39.
- testB-prefix: the layer engages Stormshackler Rynea 49 yd out (grab_and_go, objective true) at 11:11:29, she is looted at 11:11:53, 427297 is credited at 11:11:54: the kill comes before the trigger credit.
- testB: walking_to_trigger (areatrigger 99450305, 51.3 yd) 11:16:26, 427297 0->1 11:16:31, credited 11:16:32, Rynea attacked 11:16:59, 427185 0->1 and step 696 done 11:17:12.
- testA: step 695 credits 427297 at 11:21:24, 427185 0->1 and step 696 done 11:22:38, turned in 11:22:56.
