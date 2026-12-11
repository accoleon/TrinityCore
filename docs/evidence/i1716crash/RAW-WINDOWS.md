# Raw windows (item 1716, worldserver crash in the Prayer of Mending 4pc aura script)

Archived under the root repo's `stacks/evidence-archive-2026-12-10/docs/evidence/i1716crash/`:

| file | md5 | what |
|---|---|---|
| Server.log.2026-12-11_01-22-58 | 935d798e8e29ce75e4f1dfe508ea5c6a | unfixed bots 425b5e4fad: Server.log of the boot that crashed after `bots logout Dunoubrela` mid Nek'zali pull |
| Bots.log.2026-12-11_01-22-58 | 2e777531962b22202140db5382318354 | the same boot's Bots.log |
| kernel-segfault-repro.txt | 1b92115cb5367c5a7a240a0e5a382345 | journalctl -k segfault line of the reproduction |

The original crash's windows are in `stacks/evidence-archive-2026-12-10/docs/evidence/i1716h/final/` (runtime archive).
Cores (systemd-coredump): original pid 2306986, reproduction pid 2688750.
