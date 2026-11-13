# i981-sailor-vision-click raw windows

Archived under `stacks/evidence-archive-2026-11-13/docs/evidence/i981-sailor-vision-click/`:

| file | md5 | what |
|---|---|---|
| fixed-Tealth.log | c4bd3c8e08d347083cb6807dd5bb5ee1 | Bots.log lines for Tealth since the boot of the fixed build (movie 858 started after the click) |
| telemetry-Tealth.log | f5c77979940e0967dd3656c309a0a8e3 | `tools/telemetry/telemetry slice-i981 timeline Tealth --limit 0 --full`: `Guide.interact.click` entry 139645 quest 46727 `credited` total 1 -> 2 (00:09:34 and 00:13:45 PST, the second on the reviewed 739f59ff9d build), then `Guide.quest.turned_in` 46727 and `Guide.quest.accepted` 46728 at 00:13:55-56 PST; an earlier give-up (00:03 PST, before the quest was restaged) now lists 337818's source as `spellclick spell 274244 of creature 139645` |

Baseline (unfixed `no spawn anywhere` text, step 106042): `stacks/evidence-archive-2026-11-12/docs/evidence/i980-objective-floor/telemetry-Tealth.log` (md5 0f3ee92af9267d51c77d98937177fad9).

Acceptance: `tools/observe/observe slice-i981 check --since-boot docs/evidence/i981-sailor-vision-click/acceptance.check` (2 passed).
