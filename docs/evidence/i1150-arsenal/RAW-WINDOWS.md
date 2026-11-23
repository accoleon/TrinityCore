# Raw windows for i1150-arsenal

| raw file | md5 | window |
|---|---|---|
| `stacks/evidence-archive-2026-11-23/docs/evidence/i1150-arsenal/bots-events.sqlite` | `8ea85b1ac8ade387e3b171320fb46a53` | slice-i1150 runs 1-6, 2026-11-23 10:58-11:38 PST; bot Arsenalpal (guid 84) |
| `stacks/evidence-archive-2026-11-23/docs/evidence/i1150-arsenal/bots-events-run2.sqlite` | `ededb8a0e1047b5f52c3f1bac120e212` | slice-i1150 runs 10-15, 2026-11-23 11:59-12:36 PST (re-run 2: runs D-G; acceptance run G 12:23:17-12:35:38); bot Arsenalpal (guid 84) |

`events.txt` is cut from it with `tools/telemetry/telemetry <path> timeline Arsenalpal` (commands in the file).

`events-run2.txt` is cut from `bots-events-run2.sqlite` the same way (commands and the kind filter in the file). `run2.check` is the acceptance check (`tools/observe/observe slice-i1150 check docs/evidence/i1150-arsenal/run2.check`).
