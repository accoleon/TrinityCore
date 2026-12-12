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
| after3 | 46c739d825 (rotation hold gate, Intimidation and Storm Bolt scripts, order lead) | after3/Server.log | e58ceab70f50bab7de3c438adc45383f |
| after3 | 46c739d825 | after3/bots-events.sqlite (`VACUUM INTO`) | 3b35a242146a3d724ff3d1d7fbd6dcc5 |

Pulls counted (encounter id -> instance): before 1->i1, 2->i3, 3->i4, 4->i2, 9->i5; after1 16..20 -> i11..i15;
after2 27->i16, 28->i19, 29->i18, 30->i20, 31->i17; after3 (stage after3.stage, suffixes ea..ee) 39..43 -> i21..i25 (39->i24,
40->i22, 41->i21, 42->i25, 43->i23 by duration). Pulls of instances whose bots were logged out at a restart (wipes,
interrupted) are not counted.

`scripts/amani_control.py <Server.log> <bots-events.sqlite> --instances <ids>` writes `<side>/amani-control.{txt,json}`;
every side's file is regenerated from the same raw files with the immune codes corrected (7, 8: SPELL_MISS_IMMUNE,
IMMUNE2; the earlier count read 5, 6, which are block and evade) and each overlap >=250 ms listed with whether its bot's
order of that spell fired on the Amani within 3 s before it. `scripts/stun_spells.py <bots-events.sqlite> --since-ms <t>`
writes `<side>/stun-spells.txt` (Intimidation and Storm Bolt orders and stun rows from the side's first staged event).
