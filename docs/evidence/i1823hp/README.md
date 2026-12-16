# Staged spec before the talent export (Holy paladins seated as damage)

- Cause: `BotLfgMgr::OnBotStaged` (create line) clears the staged `finder_role`; on a restage while the finder
  still holds the last run's damage seat, `BotLfgMgr::ApplyQueuedRoleSpec` respecs the Holy paladin to
  Retribution (`lfg_role`). The plan ran `finder_role` after `level`/`spec`/`talents`, so the talents line saw
  spec 70. Fix: the plan emits `finder_role` right after `login` (`BotStageFile.cpp`, `Emit`).
- Run: fresh stage (211/211 ok), restage after the raid entered instance 1 (210/211 ok; the one fail is the
  raid's finder entry, the group already in the finder), both Holy paladins stay spec 65 with talents 82/82.
- `paladin-spec-events.txt`: the restage window (lfg_role 65->70, then the spec line 70->65, finder role holds).
- `stage-spec.check` / `.out`: 4/4. `nekzali-ref.txt`, `twin-fangs-ref.txt/.json` (default reference
  vNkXcCVTYx2p8BZD#1), `twin-fangs-ref-YrXcwT3CxzbGtPQg-6.txt` (the stage roster's own Twin Fangs kill).
- `other-stages.txt`: the other 20 stored `docs/reference/wcl/*.stage` files staged on this slice (a suffix per file):
  0 `the loadout cannot be applied` lines. Unrelated failures listed there: five raid lines refused by the finder
  (`dungeon N is locked for <bot>`), and `3421-...-c8N64RMyFKbCwGJD-7` refused as a whole (`'Lordarm' is not a
  valid character name`, with or without a suffix).
