# Affliction and Beast Mastery: missing mechanics, dummy and Nek'zali pull (slice i1385au)

- `dummy-*.stage`: one level 90 bot per spec at the Raider's Training Dummy (spawn 850249), wing1-au.stage gear, the raid
  finder p50 template's talents (Soul Harvester; Pack Leader). `dummy-before.txt` (bots-branch binary), `dummy-after.txt`
  (first fix), `dummy-after2.txt` (+ Nightfall damage, Demoniac's Fervor), `dummy-after3.txt` (+ Withering Bolt, Wicked
  Reaping from channels), all from `dummy_mix_pets.py` (pets and summons by creature entry). `dummy-shares.txt` sets the
  shares against retail.
- `wcl-*-low.txt`: `../run31-caster-rotations/spec_mix.py` on Ula'tek (3492) and Nek'zali (3470), raid finder.
- `wcl_per_hit.py` -> `wcl-ulatek-*-per-hit.txt`: each spell's mean hit over a reference spell's mean hit (Cobra Shot,
  Shadow Bolt), hits per minute, uptime: gear-independent per-hit comparison.
- `wing1-av.stage` -> `pull-encounter-1.txt/json`: organic wing 1 raid finder (3316) run, Nek'zali kill 6:46,
  `tools/telemetry/telemetry i1385au encounter 1 --wcl` on the build before the Withering Bolt commit.
