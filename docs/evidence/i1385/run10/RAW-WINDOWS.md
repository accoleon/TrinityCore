# Raw windows (archived, not in the tree)

Archive root: `stacks/evidence-archive-2026-12-08/docs/evidence/i1385/run10/`

| file | md5 | what |
|---|---|---|
| Server.attempt1-aborted.log | d0f2e551b97cb05b89369c8f1df6ec9c | code 106009bc6b: the slice's bot_guide_step_path rows for steps 260949/260950/260970 were empty (the guide import at `stack.sh new` replaced them after the updater applied 2026_12_08_06), so the tank walked the long way round through the trash; stopped before any pull, not counted |
| Server.attempt2.log | 5891edb4baf0654d35aaa0a7536a5691 | code 106009bc6b (step_path re-applied by the updater): pulls 1 (The Coiled Altar 402.4 s) and 2 (Ula'tek 399.7 s) |
| Server.attempt3-stalled.log | 2818be4c82eab293089ad98a788b68f7 | code 106009bc6b: pull 3 (The Coiled Altar 403.1 s); Korban released to the entrance 7 s before Kozal's Return landed, died 5 times walking back, his fight held the Ula'tek pull; stopped for the corpse-hold fix |
| Bots.attempt3-stalled.log | 6d53f74548c3085d43e55b9059d99208 | the same boot's Bots.log |
| Server.attempt4.log | 94d4c9ffbaa79ffaef4a6e137a38729f | final code 8b8e16872f: pulls 4 (The Coiled Altar 418.7 s) and 5 (Ula'tek 409.5 s) |
| Server.attempt5.log | 41b4ab263d41d605d52dc252f673818e | final code 8b8e16872f: pull 6 (The Coiled Altar 791.5 s, 12 Spirit Erasure deaths, wipe recovery stood down after 600 s), a new finder group in instance 4: pulls 7 (The Coiled Altar 398.7 s) and 8 (Ula'tek 680.7 s, Ula'tek back at 100% at t=220 s while Gore Rattle stayed at 52%) |
| Server.attempt6.log | a0fe21ec79af7af6c9954068f7bb88c2 | final code 8b8e16872f: pulls 9 (The Coiled Altar 423.1 s) and 10 (Ula'tek 427.6 s) |
| bots-events.sqlite | cd8409e0cd6d220dfc1e109dcc0a9b26 | `sqlite3 -readonly ... .backup` after attempt 6; every pull's events (pulls 1-10) |

Warcraft Logs references (`wcl-abilities-lfr.json`, `wcl-damage-taken-lfr.json`) are run 8's:
`stacks/evidence-archive-2026-12-08/docs/evidence/i1385/run8/encounters/`. The encounter reports of pulls 4-10 were
read with `--offline` (Warcraft Logs answered HTTP 429).
