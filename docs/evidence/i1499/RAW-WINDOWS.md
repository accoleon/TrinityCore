# i1499 raw windows

Telemetry timelines of bot Lumtest (human paladin, level 28) on Ohn'ahran Plains step_order 150 (quest 66652),
exported with `tools/telemetry/telemetry i1499 timeline Lumtest --full`.

| file (under stacks/evidence-archive-2026-12-06/docs/evidence/i1499/) | md5 | window (PST) |
|---|---|---|
| before-fix-timeline.log | c054fd3b801833ed30c058985e459b66 | 06:27:40-06:41:00, build 6cbb0a4a78, plus the Bot.Retreat.Enabled = 0 probes |
| after-fix-ret-timeline.log | 4a4706dc61ec6a2cadfdd6a0cdd0b48c | 06:47:00-06:53:00, build 5839acfc27 + spear SQL, Retribution |
| after-fix-holy-timeline.log | 154b66291923958e389d752e3f880be6 | 06:53:20-07:03, same build, Holy |

`acceptance.check` is run with `tools/observe/observe i1499 check docs/evidence/i1499/acceptance.check` after `saveall`.
