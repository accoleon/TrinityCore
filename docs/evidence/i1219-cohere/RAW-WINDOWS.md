# Item 1219 cohesion: raw windows

Archived under `stacks/evidence-archive-2026-11-25/docs/evidence/i1219-cohere/` (not in the tree):

| file | md5 | what |
|---|---|---|
| bots-events.cohere-9e0f903d37.sqlite | 2fa1edc05cdf0402c3132b559ec95f8f | the slice's bot event log, both runs (run 1 from 1795657409631 ms, run 2 from 1795658422773 ms to 1795659612306 ms) |
| Server.log.run1-b3cdb89e4b | 589300d22315aa95ba81db116ad5b4fd | Server.log window of run 1 (build b3cdb89e4b, 01:43:30-01:56:29 UTC) |
| Bots.log.run1-b3cdb89e4b | 93be1e2556128ca8be3a3c72dd8355ff | Bots.log window of run 1 |
| Server.log.run2-9e0f903d37 | 82a7eb89f56f9ec369887a1ee851aec0 | Server.log window of run 2 (build 9e0f903d37, 02:00:23-02:20:13 UTC) |
| Bots.log.run2-9e0f903d37 | 9e50e3ef09d334aa09fab03ad7c6b7fc | Bots.log window of run 2 |

Tally: `python3 -I tally.py <bots-events.sqlite> --since-ms 1795658422773` (run 2); `--since-ms 1795657409631` covers run 1 and run 2
together (both are group Party-0-000000000001 instance 1: the worldserver restarted between them).

Runs 3 and 4 (same archive directory):

| file | md5 | what |
|---|---|---|
| bots-events.cohere-5e094e1802.sqlite | d039d7b06954dc0b4b80e00edb8c828c | the slice's bot event log through run 4 (run 3: 1795660115231-1795661022106 ms, run 4: 1795661152458-1795662432410 ms) |
| Server.log.2026-11-26_02-43-43 | b83a956740a9b590aad505b17ed90b74 | Server.log window of run 3 (build 2792b6f351, 02:28:36-02:43:43 UTC) |
| Bots.log.2026-11-26_02-43-43 | 959ce9d244e08fd4529b78d2412deeab | Bots.log window of run 3 |
| Server.log.2026-11-26_03-07-13 | ce12825b5ebf506f02e1125f6b2139a6 | Server.log window of run 4 (build 5e094e1802, 02:45:53-03:07:13 UTC) |
| Bots.log.2026-11-26_03-07-13 | b44d6c55a55bd05797a0c7c82050241a | Bots.log window of run 4 |
| Server.log / Bots.log .2026-11-26_02-45-27, _02-45-53 | 1845c86d5a538f30437c37af3320584e, bb4450f286656f81780f59bee3ecc51e / f58aaa5033778b7ef731c17a83df47c0, 7a769416f8068c9731465e18246fb764 | the 5e094e1802 boot and the queue reload before run 4 |

Run 5 (build 0785c635b4, guides recompiled from main 64054ec with step-path-overrides.tsv and imported into the slice's
characters DB only):

| file | md5 | what |
|---|---|---|
| bots-events.cohere-0785c635b4.sqlite | 450a297b0facf7fb7692b5fe4aa306c1 | the slice's bot event log through run 5 (1795665193356-1795666951485 ms) |
| Server.log.2026-11-26_04-22-32 | 83e7b00257f2a3301b9d7e2d96d2b777 | Server.log window of run 5 (03:53:14-04:22:32 UTC) |
| Bots.log.2026-11-26_04-22-32 | 1d44f846de5e2ba447bb361b5958dfe3 | Bots.log window of run 5 |
| Server.log.2026-11-26_03-53-14 | 4d2d3c0c302487fd8b15d4e46695bc33 | the 0785c635b4 boot (BotGuideMgr: Den guide 28 steps, 18 path waypoints in 2 steps) |
| guide-compile.log | e3c8fad6655944a212e5775f42e5b783 | compile_guides.py output ("dungeon step paths replaced by step-path-overrides.tsv: 2 step(s)") |

Run 6 (phase A pass, build 002ff9f720) and phase B (attempt 1 on 9c52d7770c, attempt 2 on 233739f60b, the SFK spot check):

| file | md5 | what |
|---|---|---|
| Server.log.2026-11-26_04-57-01 | ae47f6e8a2acb0384009ec75c76ddd29 | run 6 window (04:30:23-04:57:01 UTC), phaseA-run6.check |
| Bots.log.2026-11-26_04-57-01 | cd5fb9cbc69c544776f219391d7f713f | run 6 Bots.log |
| bots-events.cohere-233739f60b.sqlite | a35367fbef06b53af396243db3a2bab0 | the slice's event log through phase B attempt 2 and the SFK spot check |
| Server.log.2026-11-26_05-30-01 / _05-40-17 | 011df2995251705ae81a54b8dce0c7ad / 69e6998473c3ea18d2a8fe05a256bd71 | phase B attempt 1 (05:01:31-05:40:17 UTC) |
| Server.log.2026-11-26_05-42-47 | b11ef90972c17af01dfbae3e29baa045 | the 233739f60b boot |
| Server.log.2026-11-26_06-55-45 | e09a6e7613766bfefd0b01f4bbaf7464 | phase B attempt 2 and the SFK spot check (05:42:47-06:55:45 UTC) |
| Bots.log.2026-11-26_05-30-01 / _05-40-17 / _06-55-45 | 525c04f4e5f0f0c2a5a114db529d74d8 / 4721bc62f6494623ac1e9e5fe89cb22a / c93781edcb2c8f6e6a46eca511fe66b4 | the same windows' Bots.log |

Verify run (build c5f5673afb, three all-bot finder parties, instances 1-9; 07:06-08:04 UTC):

| file | md5 | what |
|---|---|---|
| bots-events.cohere-c5f5673afb.sqlite | 29fb5fe86313b502f266d1f5e69cc73a | event log (run_id 17 from 1795676774954 ms); verify-report.txt, verify-summary.txt, verify-tally.txt derive from it |
| Server.log.2026-11-26_08-04-00 | 525920945806066f031a350c5f68ed55 | Server.log window of the verify run |
| Bots.log.2026-11-26_08-04-00 | fa82306d5fdff4be22da525886d5a599 | Bots.log window of the verify run |

Verify2 run (build fad0bb5110, run_id 19 from 1795680402092 ms; 08:06-09:00 UTC):

| file | md5 | what |
|---|---|---|
| bots-events.cohere-fad0bb5110.sqlite | 97bc89cd9a41744a4fb43848d6fa4538 | verify2 window |
| Server.log.2026-11-26_09-00-27 | 6ba4c4e700598a984ef0ec82144bd84f | verify2 window |
| Bots.log.2026-11-26_09-00-27 | b75c224d4dd26570ce91df3915fbbde2 | verify2 window |
| Bots.log.2026-11-26_08-06-50 | 98a2f286dd4049f76edec7fd46d5f56c | verify2 window |
| Server.log.2026-11-26_08-06-50 | ad5e44ad5a3680195ee63b1fa348b8c3 | verify2 window |
| Bots.log.2026-11-26_08-33-46 | f977886b52b5863b078db297225f0e1e | verify2 window |
| Server.log.2026-11-26_08-33-46 | 3866b36536260cfbc0e9e321b6ce1dd2 | verify2 window |
| Bots.log.2026-11-26_08-34-21 | c3b26a58a00527a980a649297877305f | verify2 window |
| Server.log.2026-11-26_08-34-21 | f4c4d304b1dcd15585d5323ceb035046 | verify2 window |
