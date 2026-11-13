# Item 946 raw windows

Archived under `stacks/evidence-archive-2026-11-12/docs/evidence/item946-horse/` (slice `slice-i946`):

| file | md5 | what |
|---|---|---|
| baseline-3a523730a5-Bots.log | 83acfb1e918820b8ec887118d9b44cb8 | Bots.log of the unchanged-build boot (telemetry run 2) |
| fixed1-c9fe3bb38e-Bots.log | 4179434f1a72300b9117c6c0f78e7140 | fixed arm 1: guards + attacker-first torch (run 4) |
| fixed2-e74af1e4ae-Bots.log | 39a9cd33269fd7a3198242208466bd96 | fixed arm 2: + area-covering aim, target guids (run 6) |
| bots-events.sqlite | 65a2e375ada5d079d0bf314800828370 | the slice's bot event log, all runs (`ride-windows.sql` reads it) |

The `*-lines.txt` files here are `grep -E` excerpts of those logs (the seat line, regroup lines, 215 refusals,
seat-gate lines, Throw Torch 67063 casts); `ride-windows.txt` is `ride-windows.sql` over the archived sqlite.
