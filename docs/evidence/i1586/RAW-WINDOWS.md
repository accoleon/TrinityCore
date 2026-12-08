# Raw windows for docs/evidence/i1586 (item 1586)
Archive: stacks/evidence-archive-2026-12-07/docs/evidence/i1586/

Logs (slice-i1586):
- 313d2a5ec7de1a0b609baa804dda7ed9  Server-before.log - binary 6ab16d405a (before the change): wind A1, 1252825 only.
- f1507559ceede89483d0b28b0da8ab43  Server-test-build-variants-1.log - test build, cycle % 3 picks the visual route
- 755223c61a1310828d46358f58074f31  Server-test-build-variants-2.log - (areatrigger 99158601 / PlaySpellVisual 161413 / PlaySpellVisualKit 231116), the overhead shots.
- b989634b831023c7da7f2f120c84c16d  Server-final-boot.log - the final boot (banner 6ab16d405ac3+, the tree committed as e8752177de),
  three rolled windows joined; acceptance.check reads it: kept-shelter and dropped-path GM checks (instance 1), the bot
  party Qatank/Qaheal/Qamagea/Qamageb/Qamagec (instance 2, finder party, Den of Nalorakk Normal 3051, from the entrance).
- 5d849cdfbabe3de6a401e63b620235ff  bots-events.sqlite - the bot party's Dungeon.shelter rows (shelter-rows-bot-party.tsv) and the
  Snowdrift hazard / shelter leg rows of Qamageb (guid 94) in wind 9.

Client recordings (1280x720, 60 fps, game audio):
- 33c39bfb4288566e3144a398e4fd9cb4  20261207-225821-A1-unsheltered-before.mp4 - before: one wind unsheltered at (4450,-5560); a red/purple tint
  (ScreenEffect 1934) and the frostbite aura model, no streaks, no wind sound.
- cb494be93d44516fe2ff5e109efa24e3  20261207-231034-A4-variants-unsheltered.mp4 - test build, three winds: kit 231116 sent directly
  (t 16-24, faint streaks, sound), areatrigger with SpellForVisuals 1233875 (t 66-75, full-screen streaks, sound),
  SMSG_PLAY_SPELL_VISUAL 161413 (t 117-126, nothing).
- 651b1ab8525f18f11d2cefaf070202c2  20261207-234224-after-sheltered-then-unsheltered.mp4 - after: two winds sheltered on patch 3 (t 9-18, 59-68),
  then unsheltered at (4450,-5560) (wind-after.test).
- be021b3676f7ee01b3516f938aec0a9c  20261207-234454-after-sheltered-wide.mp4 - after: one sheltered wind, camera pulled back
  (wind-after-sheltered-wide.test).

Shots and maps:
- *top-<x>-<y>.png: overhead shots (camera straight down, facing north: screen up = +X, screen left = +Y), centred on
  the GM character at (x, y) (topdown-1/2/3.test).
- *after-*.png, *A1-*.png, *A2-*.png, *A4-wind-*.png: wind shots before/after and per visual route.
- 6de8dca58802a6397ac864351ebf505d  terrain-texture-map-new-ellipses.png, dd5c739126246ac851f3baac800b1bd7  terrain-texture-map-old-ellipses.png:
  dominant ground texture of tiles 23-24 x 41-42 (green 12zam_grass03 5888025, brown 12zam_dirt02 5869897, white snow,
  blue ice, grey rock), boulders (black rings, the unk_exp11_59134xx models), ice chunks (cyan), ice WMOs (blue), and
  the shelter ellipses (red).
- *.wth.log: the run-test request/reply logs.
- terrain.py, run_terrain.py, height.py, patches.py, fit.py, render.py, render_new.py, casc.py, rawdb2.py: the throwaway
  readers (CascLib from dep/CascLib built as a shared library; WDC5 raw columns through dev-tools/wowdb2's reader).

## Attached, owner-only wind visual (binary 22e617f129)
Archive: stacks/evidence-archive-2026-12-08/docs/evidence/i1586/

Log (slice-i1586, instance 1):
- ee92730efc6bab6a1cbee300e612e663  Server-final-boot-run2.log - the whole final boot (banner rev. 22e617f12976, one window);
  acceptance.check reads it as Server.log --since-boot: the running wind (cycle 13), the party winds (cycles 15-18), the kept
  shelters, the dropped path points and the party's Squall kill (1761986).

Client recordings (1280x720, 60 fps, game audio; music off from the solo-still recording on):
- b8e6f29c729033f61e1e2f1c13ba94d1  20261208-003825-wind-follow-run.mp4 - recording 1 (wind-follow-run.test): Rayna autoruns about
  38 yd from (4450,-5560) during wind 13 (t 17-27); streaks and wind sound stay up through the run and end at the wind's end.
- 77e79df59a1593b89a0303689034cc68  20261208-003326-wind-follow-run.mp4 - the same run with the camera close in (wind 7, t 55-65).
- e036d3c1443969f76ff979ec73eff2c2  20261208-003737-wind-solo-still.mp4 - solo baseline (wind-solo-still.test): Rayna alone at
  (4450,-5560), wind 12 at t 37-47.
- 6fd948600203612cdfbca41f065bca6e  20261208-004237-wind-party-still.mp4 - recording 2 (wind-party-still.test): Rayna and four bots
  within 5 yd at (4450,-5560), same camera as the solo baseline; winds 17 (t 8-18) and 18 (t 58-68).
- f72327abe78b147249996a6ae06b3a64  20261208-004056-wind-party-still.mp4 - the same party, camera not pulled back (winds 15, 16).
- density.sh / density2.sh (112f30c19d98f47b52f6ac6e5fca3205, 8f1f9bef7e5fc49a3c916529a4498662): per-second mean frame-to-frame
  luma difference in a crop (snow 220x140+340+310, sky 300x100+140+30) and per-second audio RMS (ffmpeg astats).

Shots: *run-wind-stopped/run-calm.png, *solo-still-*.png, *party-still-*.png. *.wth.log: the run-test request/reply logs;
squall-kill-party-run-test.out (9fb938ea53f7c1f07b0737980bb6cc51): the Squall run's run-test output; its final wait-log (from now)
started after the death at 1761986 and timed out, which squall-kill-party.test now asserts over the boot instead.
