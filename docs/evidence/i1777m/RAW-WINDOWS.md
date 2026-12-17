# Raw windows (not in the tree)

Archive root: `/home/accoleon/wowmidnight-runtime/evidence/i1777m/`.

| window | file | md5 |
|---|---|---|
| structured events, both waves: before (6229b77611, bots tip = slice/i1777l's code) from 1797531933552 to 1797533084021 (stopped mid-run), after (fa19b8b042) from 1797533181368, run ends 1797534428978 / 1797534461499; the a/b parties ran both waves, c/d (staged for the after wave) only started a run after the a/b runs ended and are cut from `after` | `bots-events.sqlite.zst` | 4db348684d04d237f3f93894e43a6757 |
| before boot (6229b776110c) | `Server-before.log.zst` | ca5c7b98a4d3478f0cb24893ff9b94ab |
| after boot (fa19b8b0424c) | `Server-after.log.zst` | 01d98657fca93a01c086c687688851ef |
| the slice's bots.conf of the runs | `bots.conf` | 14f164606360e85528f59a1059d9a778 |

The scored after window is the archive with every event of the c/d bots and every event after 1797534462499 deleted.
