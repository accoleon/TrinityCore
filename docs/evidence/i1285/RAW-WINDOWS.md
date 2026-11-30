# Item 1285 raw windows

Archived outside the tree under `stacks/evidence-archive-2026-11-30/docs/evidence/i1285/` (path | md5 | lines | bytes).
Each round's Server.log / Bots.log / bots-events SQLite was copied at the restart that ended it (the SQLite with
`sqlite3 .backup`); `*-stage-*.txt` are the staging drivers' outputs (`stage.py`, `place.sh`).

| name | archived path | md5 | lines | bytes |
|---|---|---|---|---|
| scope 1 (d2ccf6b493) Server.log | scope1-Server.log | 109498b7e607be453ef0b99e3a1293f0 | 9988 | 1186698 |
| scope 1 Bots.log | scope1-Bots.log | 1ecf51e6f05a6bdb9754a1f5b042341a | 4730 | 1066975 |
| scope 1 bots-events | scope1-bots-events.sqlite | d87d8fcda02cd5deebe4af0cc5059049 | - | 150196224 |
| scope 1 ledge placements | scope1-stage-ledge.txt | f73a8fd22841672e626e7eff8ed63384 | 12 | 909 |
| scope 1 wipe placements | scope1-stage-wipe.txt | c9abc1c03b0b32d902544acff90b8017 | 51 | 4722 |
| staged round 1 (c1c5191d06) Server.log | staged1-Server.log | 83ac55673aa22b69ecaee9c705084123 | 10765 | 1261643 |
| staged round 1 Bots.log | staged1-Bots.log | 55d7e10df1eea3e757a8ad7d4a40b62e | 5296 | 1198934 |
| staged round 1 bots-events | staged1-bots-events.sqlite | b9bce7a5cb65432bb741a7dfe81cce20 | - | 302526464 |
| staged round 1 placements | staged-stage-ledge.txt / staged-stage-wipe.txt | c1d9a8fb88a7a99ec8c70b0ccd017012 / 3ac6aa400fa778af299d66c4c6bd7d7e | 51 / 35 | 4749 / 3176 |
| staged round 2 (8191c3a2c0) Server.log | staged2-Server.log | 762d4fe5a871272e5cff028cf89dc287 | 15869 | 1912715 |
| staged round 2 Bots.log | staged2-Bots.log | b7bf04972b64fd97905c7e7d0c493cec | 7733 | 1747908 |
| staged round 2 bots-events | staged2-bots-events.sqlite | 766ab03d26f0c6e457add74a3dc89798 | - | 519151616 |
| staged round 2 placements | staged2-stage-ledge.txt / staged2-stage-wipe.txt | 3fa7ac4b29260b9c66d8c97df2458db1 / 0a1e8615dd795784914654a3d0b24857 | 51 / 51 | 4749 / 4722 |
| staged round 3 (c198b9abd4) Server.log | staged3-Server.log | 9855001aa7718be4b293c21a1a806441 | 20713 | 2497270 |
| staged round 3 Bots.log | staged3-Bots.log | a30d47eddde440cb881e717734e1f497 | 9380 | 2169611 |
| staged round 3 bots-events | staged3-bots-events.sqlite | 6f0adbd51423220f11d4493daf95708d | - | 791044096 |
| staged round 3 placements | staged3-stage-ledge.txt / staged3-stage-wipe.txt | b900f52eb5d4e57862ecdc0a6b35830e / 44eeef3b76b905f4c2c141aaaf52299c | 51 / 51 | 4749 / 4722 |
| round 4 (2a1c2b3a2b) Server.log, 10:48-11:32 PST (rolled by the reload that ended it) | round4-Server.log | 2dba9bca91af1e483bd43e8e14f6cda9 | 18901 | 2276295 |
| round 4 Server.log after that reload | round4-after-reload-Server.log | 20a1284fb58401666f48a79e9e73a89e | 443 | 56340 |
| round 4 Bots.log | round4-Bots.log | e4c7e60b0bf83ff9ddae83bd7ea205e1 | 8673 | 1995929 |
| round 4 bots-events | round4-bots-events.sqlite | 0b43990d63de6ee6d359b9656f34bdc1 | - | 1068666880 |
| round 4 update time diff samples (`server info` every 60 s) | round4-update-diff.txt | 8c17048e661fad2812ce61e393426081 | 47 | 2820 |
| round 4 placements (one driver per party) | round4-wipe-{A,C,E}.txt, round4-ledge-{B,D,F}.txt | 147ab73c67e45f00906cd89dc613d52c, 477cd5ef4a3076015eeb1483f705275e, eeda9033efd54f66b369edac5bc247fd, 8cc2bc86182c6026fb785d75caffd3cf, 39462a88f223d64d3a20da24958a758b, 2631c847f823cd16c07ea437b5a49682 | 21 each | ~2 KB each |
| round 5 (c6b2b6c82b) Server.log, from the 11:38 PST reload | round5-Server.log | e378f3ec479ae078e26087ff5ae4f4ab | 14388 | 1677905 |
| round 5 Bots.log | round5-Bots.log | 4d82ef5156089040bf4f8f0751f4d056 | 8165 | 1947514 |
| round 5 bots-events | round5-bots-events.sqlite | 2e392a1595c934cf3093b2f6da98a8e3 | - | 1274978304 |
| round 5 placements | round5-ledge-{1,3,5}.txt | 8c62fd7362cb7c8c7c9433c937f1e558, 554665b80bdc360c51b267aad6791b7b, 0816d6baffdec323bbc0cfaa8bf854b4 | 17 each | ~1.6 KB each |
