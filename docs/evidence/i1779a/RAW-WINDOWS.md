# Raw windows (not in the tree)

Archive: `stacks/evidence-archive-2026-12-13/docs/evidence/i1779a/` (root repo runtime stacks directory).

| side | file | md5 | what |
|---|---|---|---|
| before | before/Server.log | e67f12413aa1b76a38a9ba5ce676873f | bots tip ac31d43277 boot: five Nek'zali kills (Hungering Pyre lines `[3470 t=.. iN]`) |
| before | before/Bots.log | 211970b28ea87a0e01dcaa3e7d1b59d5 | same boot |
| before | before/bots-events.sqlite | 041e0cdfc1c0079da5f3e656ddb5f374 | events up to the before side (encounters 1-5) |
| after1 | after1/Server.log | 74e1c170ea43c95b0197a7ff6af8ad23 | 9ffca8864a boot: five kills (encounters 11-15) |
| after1 | after1/Bots.log | ae561d754323912e6f4a515d7816946c | same boot |
| after1 | after1/bots-events.sqlite | 96feb28bb31c4dc2a74e20ef58e3ba7e | events up to after1 (encounters 1-20) |
| after2 | after2/Server.log | cb8cf364595d19c33dc3fdb8d49f77cc | 20854de1a2 boot: five kills (encounters 21-25); `soak-hits.check` reads it |
| after2 | after2/Bots.log | 01c45d08248da35d62083a566e718efa | same boot |
| after2 | after2/bots-events.sqlite | 37b986efcd4fbe335d41175ac66c6452 | the slice's whole event store (encounters 1-25), copied after the stack stopped; `analysis.txt` was computed from it |

Encounters 6-10 and 16-20 are The Twin Fangs pulls of the before and after1 raids after Nek'zali; not part of this set.
