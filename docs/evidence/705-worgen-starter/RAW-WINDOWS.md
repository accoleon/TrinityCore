# Raw windows of run 4 (not in the tree)

| name | archived path | md5 | content |
|---|---|---|---|
| slice-i705-logs.tgz | `stacks/evidence-archive-2026-11-03/docs/evidence/705-worgen-starter/slice-i705-logs.tgz` | 2c4fbb403f11a8ba79a8a7d8226b89b2 | every `Bots.log*` and `Server.log*` of the run's boots (24 files, 1.9M) |
| bots-events.sqlite | `stacks/evidence-archive-2026-11-03/docs/evidence/705-worgen-starter/bots-events.sqlite` | 6b063d8d9d9f043234d19df64dbf9cd7 | the slice's event store; `run4-lines.txt` is read from it |

## Run 6

| file | path | md5 | what |
|---|---|---|---|
| Bots-run5.log | `stacks/evidence-archive-2026-11-03/docs/evidence/705-worgen-starter/run5/Bots-run5.log` | 51df749cf91e61d21fc2aa6f0a3af938 | run 5's last `Bots.log` (Wcatapult deck walk, Wexodus 24438), copied before run 6 booted |
| slice-i705-run6-logs.tgz | `stacks/evidence-archive-2026-11-03/docs/evidence/705-worgen-starter/run6/slice-i705-run6-logs.tgz` | ad975c2f5c0caf915fd5c57a3229c129 | every non-empty `Bots.log*` / `Server.log*` of the slice at the end of run 6 |
| bots-events-run6.sqlite | `stacks/evidence-archive-2026-11-03/docs/evidence/705-worgen-starter/run6/bots-events-run6.sqlite` | 380f79cda7a7dbddf18412b291880f44 | the slice event store (runs 5 and 6); `run6-events.txt` and `run5-baseline-events.txt` are extracts |

## Run 7 (14212 Sacrifices)
- stacks/evidence-archive-2026-11-04/docs/evidence/705-worgen-starter/run7/slice-i705-run7-logs.tgz md5 2eec676c3a7546bd25930e140836d9d8 (Bots/Server/DBErrors logs, all boots)
- .../run7/bots-events-run7.sqlite md5 c54b5ab2f644cccc4f2bb9902e179ea4
- .../run7/i705-wridebis-pos.txt md5 e534a29b323e66b3501c45d05cda7ef2, i705-wridetri-pos.txt md5 76dce5713f967161fc2e34f3e60663e5, i705-wridequat-pos.txt md5 884721a9d8c9e2dca0d990cb9f4ced9a (`.bots position` every 1-2 s)
| slice-i705-run8-logs.tgz | `stacks/evidence-archive-2026-11-04/docs/evidence/705-worgen-starter/run8/slice-i705-run8-logs.tgz` | ef5a39888f6aa391a4c3905081778cc7 | run 8 (14222 Last Stand): `Bots.log`/`Server.log` of the run's boots (b18f494070, + migration, c325fb590b) |
| bots-events-run8.sqlite | `stacks/evidence-archive-2026-11-04/docs/evidence/705-worgen-starter/run8/bots-events-run8.sqlite` | f355a210c1d78a822063fef9f0aae69a | run 8 slice event store; `run8/run8-metrics.txt` is read from it by `run8/metrics.sh` |
