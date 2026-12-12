# Raw windows of the i1748f set

Archived under `stacks/evidence-archive-2026-12-11/docs/evidence/i1748f/` (not in the tree).

| side | binary | file | md5 |
|---|---|---|---|
| before | 90965c5821 (d6c2ed2c55 + Combat.encounter.control rows) | before/Server.log (the boot's two Server.log files, joined at the `reload config` rotation) | b700c016c2a22cdc318cd5aeef3ba136 |
| before | 90965c5821 | before/bots-events.sqlite (`.backup`) | 6a683bd2ca50f1c47643005d668ec280 |
| after1 | c03c495337 (tactic orders, 559a50b787 code) | after1/Server.log | 7a0dd62131135af283346ead84fcc244 |
| after1 | c03c495337 | after1/bots-events.sqlite (`VACUUM INTO`) | 7315b3f75f4552eabe07ab5bb9213d2c |
| after2 | c1107e67e2 (the lead fix) | after2/Server.log | a14863ff5ea38a9aa132b882b860eccb |
| after2 | c1107e67e2 | after2/bots-events.sqlite (`VACUUM INTO`) | ccd81ad95a91ea8575850df4d1397e9a |

Pulls counted (encounter id -> instance): before 1->i1, 2->i3, 3->i4, 4->i2, 9->i5; after1 16..20 -> i11..i15;
after2 27->i16, 28->i19, 29->i18, 30->i20, 31->i17. Pulls of instances whose bots were logged out at a restart (wipes,
interrupted) are not counted.

`scripts/amani_control.py <Server.log> <bots-events.sqlite> --instances <ids>` writes `<side>/amani-control.{txt,json}`.
