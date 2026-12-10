# Raw windows for this set

The raw logs stay outside the tree, under `stacks/evidence-archive-2026-12-10/docs/evidence/i1711/`. One file per
worldserver boot (the rotation stamp is UTC).

| file | md5 | what it covers |
|---|---|---|
| Server.log.2026-12-10_12-16-02 | 3bbe0125f7ca033d5863a02452b5973e | boot 1 (bots tip 8bc12e6917): rosters va/vb/vc, three The Lost Explorers kills, the Sszorak walk and the leaders' fall near (368, 89) |
| Server.log.2026-12-10_12-31-50 | 82c042237f541681589e0640dfd932dc | boot 2 (nav link approach reach): rosters wa/wb/wc |
| Server.log.2026-12-10_12-54-28 | bb6cdb9e07b36a7969990d7f504dfb14 | boot 3 (approach refusal rows): rosters xa/xb/xc |
| Server.log.2026-12-10_13-18-08 | 3a13075fadf86b5825d9f9c02ce1b530 | boot 4 (route walk approach): rosters ya/yb/yc |
| Server.log.current | 70933c2afeab2b559d3c5cdbce9ea8de | boot 5 (spawn-anchor fill after a given-up boss): rosters za/zb/zc |
| Bots.log.2026-12-10_12-16-02 | b33652d0f9de8fa0c0789352a11f6b0d | Bots.log of boot 1 |
| Bots.log.2026-12-10_12-31-50 | d01ba340b750c128d902640ded15e968 | Bots.log of boot 2 |
| Bots.log.2026-12-10_12-54-28 | 64052acb4b4744dd53e4feb7f49a2d86 | Bots.log of boot 3 |
| Bots.log.2026-12-10_13-18-08 | bed5a77d08fb225df83e268b2f679f6e | Bots.log of boot 4 |
| Bots.log.current | 63c30f0117d50e2227473afe55ed5c15 | Bots.log of boot 5 |
| bots-events.sqlite | (a live WAL database copied while the worldserver ran; read it with `sqlite3 -readonly`) | every bot event of boots 1-5 |
