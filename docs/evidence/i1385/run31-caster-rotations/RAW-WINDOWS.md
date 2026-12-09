# Raw windows of run 31 (caster damage: Arcane Mage, Elemental Shaman, Devastation Evoker; slice i1385ao)

The raw logs stay out of the tree. Each file below is in `stacks/evidence-archive-2026-12-09/docs/evidence/i1385/run31-caster-rotations/`.
Run 29's inputs (`casting-loss-run29.txt`) are `stacks/evidence-archive-2026-12-09/docs/evidence/i1385/run29-nekzali-burst-well/bots-events.sqlite`.

| file | md5 | what |
|---|---|---|
| boot-pull1-Bots.log | 85e7388e6a306b1e0c7df9f09b186a8b | binary 3838216a3b (Amani rise point clamped, the spirit still dropped by the ground-projected summon): encounter 1 (instance 1, wipe 514.8 s); that boot's Server.log was replaced by the next boot |
| boot-pull2-Server.log | e32122ecd383aefeb0d091e923f69b0e | binary 3838216a3b+ (the tree of 73375386d9: the spirit moved to the well's height): encounter 2 (instance 1 left over, interrupted at 8 s), encounter 3 (instance 2, wipe 499.8 s) |
| boot-pull2-Bots.log | c36b0e9284f5e5418c2d319b5d24b00f | the same boot's bot lines |
| bots-events.sqlite | 3a57d8364b2a7dd0fc4209adfa225f13 | every boot's bot events: the dummy windows (dummy_mix.py) and encounters 1-3 (casting_loss.py) |

Files in this set: `dummy-before.txt` / `dummy-after.txt` (dummy_mix.py over 180 s at the Raider's Training Dummy, spawn
850249), `casting-loss-run29.txt` / `casting-loss-run31.txt` (casting_loss.py), `pull-encounter-1|3.txt|json`
(`telemetry i1385ao encounter N --wcl`), `wcl-nekzali-*-low.txt` (spec_mix.py), `wcl-arcane-clearcasting*.txt` (wcl_procs.py).
