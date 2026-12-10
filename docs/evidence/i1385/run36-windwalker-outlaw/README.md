# Run 36: Windwalker Monk and Outlaw Rogue damage (slice i1385at)

| file | what |
|---|---|
| `wcl-spec-mix.txt` | retail: `run31-caster-rotations/spec_mix.py` for both specs on Nek'zali (3470) and Ula'tek (3492), raid finder, the 10 lowest ranked |
| `dummy-ww-before.stage` / `dummy-ol-before.stage` | each bot alone in melee reach of the Raider's Training Dummy (spawn 850249), the wing 1 gear, the talents line `.bots stage save` read back |
| `dummy-ww-after.stage` / `dummy-ol-after.stage` | the same bots after the fix (talents line build) |
| `dummy-ww-after2.stage` / `dummy-ol-after2.stage` | fresh bots, default build without a talents line: the saved export string drops Whirling Dragon Punch and Killing Spree |
| `dummy-before.txt` / `dummy-after.txt` | `dummy_mix.py` over 180 s |
| `share_compare.py` / `dummy-shares.txt` | per-ability share of the dummy window beside the retail Nek'zali share, both over the abilities a spell hit records |
| `dsl/` | the rotation DSL tree with the new `native/269_windwalker.dsl` and `native/260_outlaw.dsl`, compiled into `sql/updates/characters/master/2026_12_09_13_characters_bot_rotation_windwalker_outlaw.sql` |
| `wing1-ax.stage` | run 32's wing 1 roster under the suffix `ax` |
| `pull-encounter-1.txt` / `.json` | `telemetry i1385at encounter 1 --wcl`: organic wing 1 raid finder Nek'zali kill, 391.5 s |
