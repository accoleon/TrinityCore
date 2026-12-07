# Item 1385 raw windows

Archived under `stacks/evidence-archive-2026-12-07/docs/evidence/i1385/` (paths relative to the root repo).

| file | md5 | what |
|---|---|---|
| `Server.baseline.log` | 67b5fd9b84994622d1eb21218eb22324 | unchanged tip 91b4b94ac729, mythic-provisioned gear: Nek'zali pulled, Stage One -> Intermission at t=99.3 s, both Echoes of Jawae alive and never targeted, the raid idles in the Intermission; 5 Restless Amani reach the Soulcoil Well; Hungering Pyre soaked by 6 then 4, every soaker killed (no share-damage attribute) |
| `bots-events.baseline.sqlite` | f46c6ca0986cb911b2caf7cde8e72fcb | the baseline boot's bot events (deaths by Echo of Jawae, no assist row on Echo of Jawae or Restless Amani; Hollowing Strikes on the hunter pets Wolf and Hound) |
| `Server.run1-unstaged-kill.log` | 842dcdada63a5dd593cc75b8c94c20da | first boot with the fix (ecb3d8f584 + pet taunt autocast): a raid re-formed by the stale-run sweep killed Nek'zali while the gear staging ran (not an acceptance run; kill 197 s) |
| `bots-events.run1-unstaged-kill.sqlite` | dc1d82d87423a7205f21ff51227fc551 | that boot's bot events |
| `give.pass1.out` | 11d6390ddb7933b5e7432039afddf312 | the first gear staging pass (equips refused in combat) |
| `Server.run2-locked-out.log` | 592423891ce082737c128a562087bae8 | an evidence boot that entered the run-1 instance (raid finder lockout, Nek'zali dead): the guide's kill order gave up on every boss; restage.sql now drops the staged bots' map 3004 lockouts |
| `Server.run3-evidence.log` | 698c80f3a8a24b1eb3a13d54b52bfbf2 | evidence run 3 (WCL gear): formed 22:11:03, entered 22:11:08, pulled 22:13:17, Intermission t=94.3 s, Echoes die t=127.7 / 146.4 s, Pyre soaked by 17, DONE after t=211.4 s; no deaths |
| `bots-events.run3-evidence.sqlite` | d87d46c6f32d46b8a118b430141e03cd | evidence run 3 bot events; `telemetry.run3.sql` here reads it (`telemetry.run3.out`) |
| `Server.run4-evidence.log` | c1cd3be730f2d7c5cebdb148f68cc762 | evidence run 4 (same staging, restage.sql between): entered 22:20:23, pulled 22:22:05, Intermission t=46.6 s, Echoes die t=78.7 / 105.0 s, Pyre soaked by 5, Stage Two t=105.0 s, DONE (boss damage 22:22:05.1 -> 22:24:41.0, 155.9 s); no deaths |
| `bots-events.run4-evidence.sqlite` | e94fc98e375da653141eb7d2783ac932 | evidence run 4 bot events; `telemetry.run4.sql` here reads it (`telemetry.run4.out`) |
