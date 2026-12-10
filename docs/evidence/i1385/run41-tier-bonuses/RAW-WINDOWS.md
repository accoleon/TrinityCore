# Raw windows of run 41 (12.1 class set bonuses; slice slice-i1385-r41)

The raw logs stay out of the tree. Each file below is in `stacks/evidence-archive-2026-12-09/docs/evidence/i1385/run41-tier-bonuses/`.

| file | md5 | what |
|---|---|---|
| bots-events.sqlite | 6788737c740b2e1825e001e8049e6fe4 | every boot's bot events: dummy windows (`dummy_mix_pets.py ... <since> 180 <bots>`: after 1796863775605 `ta`, before 1796863947047 `tb`, after2 1796864232398 `tc`) and encounters 1-3 |
| dummy-boots-Server.log | 0030b2ebd513c227b6b7a35a82eb5867 | the four dummy boots (fix, pre-fix scripts, fix, Akil'zon's Clarity duration fix), concatenated |
| raid-boot-Server.log | 48141b352521a8df3127ffe2d3bdc6ad | binary of commit 0399f890b8: encounter 1 (wipe 518.4 s), 2 (17.6 s re-pull before logout), 3 (kill 379.9 s) |
| raid-boot-Bots.log | 673af00c538bbb6831227dabfbe59731 | the raid boot's current Bots.log |
| tierset-lines.log | 5e3edace9af1e3dfc786404106fedc70 | every `TierSet:` line of the slice's boots |
| stage-wing1-tier.out / stage-wing1-tier-tq.out | dd131178f37445b8ef5955120917cd23 / 56760081f2cbea4349c21a899031154c | `./stack.sh stage` output of the two raid rosters: 516/516 and 541/541 lines ok, 0 failed |
