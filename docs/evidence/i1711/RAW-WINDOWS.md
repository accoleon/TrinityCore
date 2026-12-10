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

Later boots, in `run2/` and `run4/` of the same archive directory:

| file | md5 | what it covers |
|---|---|---|
| run2/Server.log.2026-12-10_13-47-27 | c6b9448cd3095fbd02d1396cf4eed271 | nav link chain build: roster t |
| run2/Bots.log.2026-12-10_13-47-27 | b7860f763ed2a679e2b45a2ce8ccd92b | Bots.log of that boot |
| run2/Server.log.2026-12-10_14-19-28 | 2ae04abcb015a34808afa1a064fb6566 | roster s: Sszorak pulls 18-20 (`run1-pull-3420-*`) |
| run2/Bots.log.2026-12-10_14-19-28 | 5a03d5f95f44c1357df3f094ae90fac4 | Bots.log of that boot |
| run2/Server.log.2026-12-10_14-24-21 | e73237798dbb570fb7eb0c0a33f46590 | chain-decides-crossing build |
| run2/Bots.log.2026-12-10_14-24-21 | 8c914a26106d782f05b7082af30b10af | Bots.log of that boot |
| run2/Server.log.2026-12-10_14-57-24 | 529994c0c463a227a8f9ada86af00526 | combat reach migration: roster n, Sszorak pulls 24-25 (`run2-pull-3420-*`) |
| run2/Bots.log.2026-12-10_14-57-24 | 85efd61072db42ecd2fb727665067703 | Bots.log of that boot |
| run2/Server.log.2026-12-10_14-58-32 | 00482ed44c55abf9e56436393c172463 | the boot that aborted on the stage reply (`send: Broken pipe`) |
| run2/Server.log.2026-12-10_15-27-23 | bf61ab29c2745b94acae6d1253c7b46e | chase-ends-chain build: roster m, link 17 ping-pong (`run3-link17-stalled-pingpong.txt`) |
| run2/Bots.log.2026-12-10_15-27-23 | 7f1fe9c65d9963e6cb5ff87627feed24 | Bots.log of that boot |
| run2/Server.log.2026-12-10_15-28-41 | 3a0778f0b908f675576c61a1b1ad9456 | a short boot before 8e86df09c6 |
| run4/Server.log.2026-12-10_16-29-36 | cb3577c21e129b88ab4ed8b14e0a6457 | 8e86df09c6: roster k, Sszorak pulls 32-34 (fresh) and 38-40 (second lap) |
| run4/Bots.log.2026-12-10_16-29-36 | 81ad132193dfb35def8db7c0b6d981a0 | Bots.log of that boot |
| run4/Server.log.2026-12-10_16-30-44 | 4d8baacf064909bb71dbf87355c16ea3 | 3c743f253f boot that aborted on the stage reply (`send: Broken pipe`) |
| run4/Server.log.2026-12-10_17-05-58 | 1dc8c99e5346c6d4b72886e82cd0b95a | 3c743f253f, `Bot.Raid.DungeonId = "3317"`: three raids, Entombed Sentinels and Vashnik (encounters 41-46) |
| run4/Bots.log.2026-12-10_17-05-58 | 400c7804510659e011adb66b1813b7c6 | Bots.log of that boot |
| run5/Server.log.j-roster | c2cef472aef9237efa56ec2ac39f35ca | 3c743f253f, `Bot.Raid.DungeonId = "3318"`: roster j, Sszorak pulls 50-52 (copied while the worldserver ran) |
| run5/Bots.log.j-roster | 387c2f5a5ba6206311a5463c69f28b5f | Bots.log of that boot (copied while the worldserver ran) |
