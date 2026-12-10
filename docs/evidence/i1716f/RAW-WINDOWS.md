# i1716f raw windows

Archived under `stacks/evidence-archive-2026-12-10/docs/evidence/i1716f/` (slice `i1716f`, `logs/worldserver/bots-events.sqlite`):

| file | md5 | what |
|---|---|---|
| encounter_aura-enc1.csv | be6836dc133b2f1b0882c963c2ac7faa | every encounter_aura row of encounter 1 (Nek'zali, before the fixes, wipe 499.8 s) |
| encounter_aura-enc3.csv | b7ec9df864c0cce5e5a9c8e825333017 | encounter 3 (first fix commit 9b87fb4264, kill 368.5 s) |
| encounter_aura-enc4.csv | 7c0ce905a021635709a5efd90eba7549 | encounter 4 (commit 850712c6ab, kill 419.2 s) |
| raid-a-tank-fall-window.csv | b29f4734da1ce7c97efcc2c1790302d0 | raid a's tank Hornarbrisa, events 5600-5750: the Travel.steer.fall (why hover, ground_z 0) at the entrance that left raid a at z 0 |

Curated in this set: `audit-before-encounter1.txt`, `audit-after-encounter3.txt`, `audit-after-encounter4.txt`, `audit-after-encounter5.txt`
(output of `proc-audit.py`), `ref-buffs-nekzali-paladins.json` (the reference paladins' Buffs tables, from
`wcl-ref-buffs.patch`), `nekzali-single.stage`, `paladin-procs.check`.
