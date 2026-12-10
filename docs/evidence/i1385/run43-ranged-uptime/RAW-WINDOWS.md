# Raw windows of run 43 (ranged uptime at Nek'zali; slice slice-i1385-r43)

The raw logs stay out of the tree. Each file below is in `stacks/evidence-archive-2026-12-09/docs/evidence/i1385/run43-ranged-uptime/`.

| file | md5 | what |
|---|---|---|
| bots-events.sqlite | 2154cfbbd7b79a840e2f0d8a7fb4214f | both boots' bot events: encounter 1 (roster `qu`, commit 219987b4fa, kill 403.0 s), encounter 2 (roster `qu` re-pulling in its old instance after the restart, ended when the roster was logged out: not a test), encounter 3 (roster `pu`, fresh instance, commit 0e9c3399df, kill 317.7 s) |
| raid-boot-Server.log | b844f048b343462cc90951f9fb3503fe | the second boot (binary 0e9c3399df): encounters 2 and 3 |
| raid-boot-Bots.log | 5dbd0a035d543418eea0f6c84d842582 | the second boot's current Bots.log |
| stage-qu.out / stage-pu.out | 27f50bd1068fdd13cd40f8bb99eda099 / 5cae41158027bbb2934ea2cb48e00b2b | `./stack.sh stage` output of the two rosters: 516/516 lines ok, 0 failed |
