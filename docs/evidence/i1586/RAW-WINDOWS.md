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
