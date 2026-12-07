# i1411-a raw windows

Archived under `stacks/evidence-archive-2026-12-07/docs/evidence/i1411-a/` (final boot, binary b7006679db):

| file | md5 | what |
|---|---|---|
| server-mythicplus-final-boot.log | 8ae0bd579cedb8699edb79b75641fa5a | every `Mythic+` line of the final boot's Server.log (181 lines) |
| setup-party-20261207T175809Z.wth.log | aed26c6dbdb21705156de1dc1fde030d | `setup-party.test` client request/reply log |
| boot2-plus3-20261207T175832Z.wth.log | 84475c34365cedab1b1bffad3c6b13ec | `boot2-plus3.test` (pieces 4, 2, 3) |
| boot2-plus12-20261207T180323Z.wth.log | 37e0fda00c117a43f92f5bc3290ee3b0 | `boot2-plus12.test` (pieces 5, 1) |

Acceptance: `observe slice-i1411a check --since-boot docs/evidence/i1411-a/run-a.check` (20 passed, 0 failed).
The `run-plus3*`, `run-plus12-*` files are the first boot's attempts (binary 5f56efc2f3; its Server.log ended at the rebuild
that added `.mythicplus discardatcompletion`); `boot2-*` repeat them on the final boot.
