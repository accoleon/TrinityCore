# i1102-task-quests raw windows

Raw files live in `stacks/evidence-archive-2026-12-01/docs/evidence/i1102-task-quests/` (outside the tree). Each `.test` in this set ran with `./client.sh slice-i1102 run-test`; its
request/reply log is the matching `<test>-<UTC stamp>.wth.log` there. The client fights were driven by `fight.sh.txt`
(TargetUnit through `.wth do target`, interact, the Retribution keys), output in `fight-*.log`.

| file | md5 | what |
|---|---|---|
| 89440-enter-20261202T022541Z.wth.log | ad9c857494621524d628fa7ceb4c4dea |  |
| 89440-exit-reenter-20261202T022656Z.wth.log | 00bca049c5e6a8c19e8215907331ebe8 |  |
| 89440-logout-a-20261202T022737Z.wth.log | 48ec1449ba5234b767d5ce689968dd19 |  |
| 89440-logout-b-20261202T023022Z.wth.log | 3b7b7f58dda025070a575b95b7726bc8 |  |
| 89440-rewarded-20261202T023251Z.wth.log | e495a2ddcd02fe1c0cc205b9c9206071 |  |
| 90849-abandon-wards-20261202T021737Z.wth.log | 669c50acb793ec0fae2177c58262b186 |  |
| 90849-abandon-wards-20261202T021808Z.wth.log | 6b5c99c00873d6adedad7926617ce856 |  |
| 90849-abandon-wards-20261202T021823Z.wth.log | 0a147ddfa99fef808aa4416fff59a189 |  |
| 90849-enter-20261202T020330Z.wth.log | 0a9699bf775291726b06797e0ff02099 |  |
| 90849-enter-20261202T020431Z.wth.log | 0dcdbc29a17b62f6de48126ab8d7ade0 |  |
| 90849-enter-20261202T020608Z.wth.log | 1fd9d4a261aa0cbd82ecc5f6da82cfda |  |
| 90849-enter-20261202T020658Z.wth.log | 5b52e2e0782b6a1b246fc516db76c478 |  |
| 90849-enter-20261202T021015Z.wth.log | 786444755e7b538c3d19bae125c0d592 |  |
| 90849-enter-20261202T021232Z.wth.log | 2b9faf812695061b4f93bb3146914f24 |  |
| 90849-rewarded-20261202T022506Z.wth.log | d0b4de20065f57bb3e98bb2668b1759a |  |
| 90849-wards-20261202T021345Z.wth.log | 691c66c10a52f164814e5d6a839f579e |  |
| 90849-wards-20261202T021424Z.wth.log | 92f5c374406c910ff00c2946846c80e2 |  |
| fight-89440-a.log | 31158a803bbd0ff86a4fe95cd6fef4db |  |
| fight-89440-b.log | e52323756a2b2cea4ea76f0bc8f65daf |  |
| fight-90849.log | 6f299649c18d174559b0771e32b5b5dd |  |
| fight.sh.txt | bdcaa9168a37d84aafedd55dfac6f3c1 |  |
| GM.log | 3e686538edba4a0ce7865e2853852fc2 | GM commands typed by the client (.go xyz, .cheat god) |
| Server.boot-0200.log | a5256a5aeda2df10fb068e4d7bc8e2b8 | worldserver boot 02:00-02:15 UTC: first Light Show entry/exit, wards 99401500..99401507 (first take) |
| Server.boot-0215.log | b6bdf5f4a9ba6a7e0b041b0ca4029d67 | boot 02:15-02:29 UTC: abandon + re-entry, re-used ward 99401500 (no credit), 90849 auto turn-in, 89440 entry/exit/re-entry, exit before logout |
| Server.boot-0229.log | b805e604e8b066428b272a04a6ae00ab | boot 02:29 UTC on (after logout + worldserver restart): 89440 restored 8/20, bot Vpdkrunf gets 90849, 89440 auto turn-in |
