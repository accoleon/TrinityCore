# Raw windows of run 36 (Windwalker Monk and Outlaw Rogue; slice i1385at)

The raw logs stay out of the tree. Each file below is in `stacks/evidence-archive-2026-12-09/docs/evidence/i1385/run36-windwalker-outlaw/`.

| file | md5 | what |
|---|---|---|
| bots-events.sqlite | 282831d3c3d635dd28a9e3e05a455f29 | every boot's bot events: the dummy windows (dummy_mix.py, share_compare.py) and the wing 1 pull (encounter 1) |
| boot-pull-Server.log | a9db1bdc5e09251dcce6aae4ef349ea9 | binary f160a5cd86: the raid boot, Nek'zali kill in 391.5 s, Dual Threat / Roll the Bones / Opportunity trace lines |
| boot-pull-Bots.log | cfa35a10a9aa7a868934ba1ff73bbb07 | the same boot's bot lines |
| Server.log.2026-12-09_23-44-37 | ece6d71313a65193ef2812395ddfe1e2 | binary 21606388b5: the boot that crashed on `spell_monk_mastery_combo_strikes` calling `AuraScript::GetTarget` outside a hook (fixed in 263aa2b57b) |
| Server.log.2026-12-09_23-45-13 | 095668eb5f7c95228065a7c8a381078b | the crash loop's next boot |
